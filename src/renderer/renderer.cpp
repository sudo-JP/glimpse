#include "renderer.hpp"
#include "renderer/context.hpp"
#include "renderer/entity.hpp"
#include "renderer/graphics_pipeline.hpp"
#include "renderer/material.hpp"
#include "renderer/mesh.hpp"
#include "renderer/texture.hpp"
#include "renderer/types.hpp"
#include "renderer/uniform.hpp"
#include "av/video_decoder.hpp"
#include "window/window.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

namespace glimpse::renderer {
namespace {
    std::pair<std::vector<VulkanVertex>, std::vector<uint16_t>> create_vertices() {
        const std::vector<VulkanVertex> vertices = {
            // Pyramid base
            {{-0.5, -0.5, -0.5}, {0.0, 1.0}},
            {{-0.5, 0.5, -0.5}, {0.0, 0.0}},
            {{0.5, -0.5, -0.5}, {1.0, 1.0}},
            {{0.5, 0.5, -0.5}, {1.0, 0.0}},
            // Apex vertex
            {{0.0, 0.0, 0.5}, {0.5, 0.5}},
        };
        const std::vector<uint16_t> indices = {
            // Base
            0, 1, 3,
            0, 3, 2,
            // Front side
            0, 2, 4,
            // Left side
            0, 4, 1,
            // Right side
            2, 3, 4,
            // Back side
            1, 4, 3,
        };

        return std::make_pair(
            vertices,
            indices
        );
    }
} // namespace

std::expected<Renderer, std::string> Renderer::new_renderer() {
    constexpr int width = 1920, height = 1080;
    auto window_res = Window::new_window(width, height, std::move("glimpse of..."));
    if (!window_res)
        return std::unexpected(std::move(window_res).error());
    auto window = std::move(window_res).value();

    glimpse::Version version{1, 0, 0};
    glimpse::ContextAppInfo app_info{"app", version};

    glimpse::ContextAppInfo engine_ctx{"engine", version};

    auto vk_ctx_res = VulkanContext::new_vk_context(app_info, engine_ctx, window, false);
    if (!vk_ctx_res) {
        return std::unexpected(std::move(vk_ctx_res).error());
    }

    auto context = std::make_unique<VulkanContext>(std::move(vk_ctx_res).value());

    const auto& vk_ctx = *context;
    const auto& device = vk_ctx.get_device();

    auto command_recorder = CommandRecorder(vk_ctx, m_max_frames_in_flight);
    std::vector<vk::raii::Semaphore> render_finished_semaphores;
    std::vector<vk::raii::Semaphore> present_complete_semaphores;
    std::vector<vk::raii::Fence> in_flight_fences;

    auto swapchain_res = VulkanSwapchain::new_vk_swapchain(*context, window);
    if (!swapchain_res)
        return std::unexpected(std::move(swapchain_res).error());
    auto swapchain = std::move(swapchain_res).value();

    const auto& swapchain_images = swapchain.get_swapchain_images();
    for (size_t i = 0; i < swapchain_images.size(); i++) {
        render_finished_semaphores.emplace_back(
            device,
            vk::SemaphoreCreateInfo()
        );
    }

    for (size_t i = 0; i < m_max_frames_in_flight; i++) {
        present_complete_semaphores.emplace_back(
            device,
            vk::SemaphoreCreateInfo()
        );
        in_flight_fences.emplace_back(
            device,
            vk::FenceCreateInfo{vk::FenceCreateFlagBits::eSignaled}
        );
    }

    auto pipeline_res = GraphicsPipeline::new_graphics_pipeline(
        {std::string(SHADER_DIR) + "/sandbox.spv"},
        m_max_frames_in_flight,
        vk_ctx,
        swapchain
    );
    if (!pipeline_res)
        return std::unexpected(std::move(pipeline_res).error());
    auto pipeline = std::make_shared<const GraphicsPipeline>(std::move(pipeline_res).value());

    auto ubo_res = Uniform<MVP>::new_uniform(m_max_frames_in_flight, vk_ctx, MVP{});
    if (!ubo_res) return std::unexpected(std::move(ubo_res).error());
    auto ubo = std::move(ubo_res).value();
    auto texture_res = Texture::new_texture(
        std::string(SHADER_DIR) + "/swirl.ktx2",
        command_recorder,
        *context
    );
    if (!texture_res) return std::unexpected(std::move(texture_res).error());
    auto texture = std::make_shared<Texture>(std::move(texture_res).value());

    // Pyramid vertices
    const auto [vertices, indices] = std::move(create_vertices());

    auto mesh_res = Mesh::new_mesh(
        vertices,
        indices,
        vk_ctx,
        command_recorder
    );


    if (!mesh_res) return std::unexpected(std::move(mesh_res).error());
    const auto mesh = std::make_shared<const Mesh>(std::move(mesh_res).value());
    DescriptorAllocator descriptor_allocator(
        vk_ctx,
        *pipeline,
        m_max_frames_in_flight
    );

    auto material = std::make_shared<const Material>(
        texture,
        pipeline
    );
    std::unordered_map<std::string, std::shared_ptr<Texture>> texture_map;
    texture_map.emplace("swirl", texture);

    std::unordered_map<std::string, std::shared_ptr<const Material>> material_map;
    material_map.emplace("default", material);

    auto entity = Entity<MVP>(
        mesh,
        material_map["default"],
        std::move(ubo),
        descriptor_allocator
    );
    std::vector<Entity<MVP>> entities;
    entities.push_back(std::move(entity));

    VulkanSyncPrimitives sync_primitives{std::move(present_complete_semaphores),
        std::move(render_finished_semaphores),
        std::move(in_flight_fences)};

    SceneData scene_data{
        .pipeline = pipeline,
        .texture_map = std::move(texture_map),
        .material_map = std::move(material_map),
        .entities = std::move(entities)
    };

    auto video_decoder_res = av::VideoDecoder::new_video_decoder(
        std::string(SHADER_DIR) + "/bad_apple.mp4",
        "swirl"
    );

    if (!video_decoder_res) return std::unexpected(std::move(video_decoder_res).error());

    auto video_decoder = std::move(video_decoder_res).value();
    RuntimeCore core{std::move(context),
        std::move(descriptor_allocator),
        std::move(swapchain),
        std::move(command_recorder)};

    return Renderer(
        std::move(core),
        std::move(sync_primitives),
        std::move(scene_data),
        std::move(video_decoder),
        std::move(window)
    );
}

void Renderer::run() {
    auto window = m_window.get_window();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_Q)) {
            glfwSetWindowShouldClose(window, true);
        }
        auto result = draw_frame();
        if (!result)
            std::abort();
    }
    const auto& device = m_vulkan_context->get_device();
    device.waitIdle();
}

std::expected<void, std::string> Renderer::draw_frame() {
    const auto& device = m_vulkan_context->get_device();
    auto fence_res = device.waitForFences(
        *m_in_flight_fences[m_frame_index],
        vk::True,
        UINT64_MAX
    );
    if (fence_res != vk::Result::eSuccess)
        return std::unexpected("failed to wait for fence");

    auto [result, image_idx] = m_swapchain.acquire_next_image(
        m_present_complete_semaphores[m_frame_index]);
    if (result == vk::Result::eErrorOutOfDateKHR ||
        result == vk::Result::eSuboptimalKHR) {
        auto swapchain_res = m_swapchain.recreate_swapchain(m_window);
        if (!swapchain_res)
            return std::unexpected(std::move(swapchain_res).error());
        return {};
    }
    if (result != vk::Result::eSuccess &&
        result != vk::Result::eSuboptimalKHR) {
        if (result == vk::Result::eTimeout || result == vk::Result::eNotReady) {
            return std::unexpected("failed to acquire swap chain image");
        }
    }

    device.resetFences(*m_in_flight_fences[m_frame_index]);

    m_command_recorder.reset_command_buffer(m_frame_index);



    // TODO: please dont do this
    // Uniform Buffer
    static auto start_time = std::chrono::high_resolution_clock::now();
    auto current_time = std::chrono::high_resolution_clock::now();
    float time = std::chrono::duration<float, std::chrono::seconds::period>(
        current_time - start_time)
                     .count();

    const auto& swapchain_extent = m_swapchain.get_extent();
    auto view = m_camera.get_view();

    MVP mvp{.model = glm::rotate(
        glm::mat4(1.0f),
        time * glm::radians(90.0f),
        glm::vec3(0.0f, 0.0f, 1.0f)
    ),
        .view = view,
        .proj = m_camera.get_projection()};

    for (auto& entity : m_entities) {
        auto& uniform = entity.get_uniform();
        uniform.set_data(mvp);
        uniform.update(m_frame_index);
    }

    auto get_frame = [&]() -> std::optional<av::VideoFrame> {
        auto res = m_video_decoder.next_frame();
        if (!res) {
            if (res.error() == av::VideoDecoder::NextFrameError::EndOfFile) {
                // uhh the error will be used later when i make smth more proper
                auto e = m_video_decoder.reset(); 
                auto retry = m_video_decoder.next_frame();
                if (retry) return std::move(retry).value();
            }
            return std::nullopt;
        }
        return std::move(res).value();
    };

    auto frame_res = get_frame();
    if (frame_res) {
        auto frame = std::move(frame_res).value();
        auto texture_name = m_video_decoder.get_texture_name();  
        auto& texture = m_texture_map[texture_name];
        auto update_text_res = texture->update_texture_with_video_frame(m_command_recorder, frame);
        if (!update_text_res) return std::unexpected(std::move(update_text_res).error());
    }

    auto err = m_command_recorder.record_command_buffer(
        image_idx,
        m_frame_index,
        m_swapchain,
        m_entities
    );
    if (!err) return std::unexpected(std::move(err).error());
    submit();
    auto present_res = present(image_idx);
    if (!present_res)
        return std::unexpected(std::move(present_res).error());

    m_frame_index = (m_frame_index + 1) % m_max_frames_in_flight;
    return {};
}

void Renderer::submit() {
    vk::PipelineStageFlags wait_destination_stage_mask(
        vk::PipelineStageFlagBits::eColorAttachmentOutput);
    const auto& command_buffer = m_command_recorder.get_command_buffer(m_frame_index);
    const auto submit_info = vk::SubmitInfo()
        .setWaitSemaphoreCount(1)
        .setPWaitSemaphores(&*m_present_complete_semaphores[m_frame_index])
        .setPWaitDstStageMask(&wait_destination_stage_mask)
        .setCommandBufferCount(1)
        .setPCommandBuffers(&*command_buffer)
        .setSignalSemaphoreCount(1)
        .setPSignalSemaphores(
                &*m_render_finished_semaphores[m_frame_index]);

    const auto& queue = m_vulkan_context->get_queue();
    queue.submit(submit_info, *m_in_flight_fences[m_frame_index]);
}

std::expected<void, std::string> Renderer::present(uint32_t image_idx) {
    const auto& swapchain = m_swapchain.get_swapchain();
    const auto present_info_khr = vk::PresentInfoKHR()
        .setWaitSemaphoreCount(1)
        .setPWaitSemaphores(&*m_render_finished_semaphores[m_frame_index])
        .setSwapchainCount(1)
        .setPSwapchains(&*swapchain)
        .setPImageIndices(&image_idx);

    const auto& queue = m_vulkan_context->get_queue();
    auto result = queue.presentKHR(present_info_khr);

    if ((result == vk::Result::eSuboptimalKHR) ||
        (result == vk::Result::eErrorOutOfDateKHR)) {
        auto swapchain_res = m_swapchain.recreate_swapchain(m_window);
        if (!swapchain_res)
            return std::unexpected(std::move(swapchain_res).error());
    } else {
        assert(result == vk::Result::eSuccess);
    }
    return {};
}

Renderer::Renderer(
    RuntimeCore core,
    VulkanSyncPrimitives sync_primitives,
    SceneData scene_data,
    std::unique_ptr<av::VideoPlayback> video_playback,
    Window window
)
    : m_vulkan_context(std::move(core.vulkan_context)),
      m_descriptor_allocator(std::move(core.descriptor_allocator)),
      m_swapchain(std::move(core.swapchain)),
      m_command_recorder(std::move(core.command_recorder)),
      m_pipeline(std::move(scene_data.pipeline)),
      m_texture_map(std::move(scene_data.texture_map)),
      m_material_map(std::move(scene_data.material_map)),
      m_present_complete_semaphores(
          std::move(sync_primitives.present_complete_semaphores)),
      m_render_finished_semaphores(
          std::move(sync_primitives.render_finished_semaphores)),
      m_in_flight_fences(std::move(sync_primitives.in_flight_fences)),
      m_entities(std::move(scene_data.entities)),
      m_video_playback(std::move(video_playback)),
      m_window(std::move(window)) {}
} // namespace glimpse::renderer
