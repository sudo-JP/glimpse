#pragma once

#include "av/video/types.hpp"
#include "renderer/context.hpp"
#include <cstdint>
#include <expected>
#include <string>
#include <vulkan/vulkan_raii.hpp>

namespace glimpse::renderer {
class CommandRecorder;
class Texture {
public:
    static std::expected<Texture, std::string> new_texture(
        const std::string& filename,
        const CommandRecorder& recorder,
        const VulkanContext& context
    );

    // getters
    const vk::raii::Sampler& get_texture_sampler() const;
    const vk::raii::ImageView& get_texture_image_view() const;
    uint16_t get_width() const;
    uint16_t get_height() const;

    std::expected<void, std::string> update_texture_with_video_frame(
        const CommandRecorder& recorder, const av::video::VideoFrame& frame
    );
private:
    Texture(
        vk::raii::Image texture_image,
        vk::raii::DeviceMemory texture_image_memory,
        vk::raii::Buffer staging_buffer,
        vk::raii::DeviceMemory staging_buffer_memory,
        vk::raii::ImageView texture_image_view,
        vk::raii::Sampler texture_sampler,
        uint16_t width,
        uint16_t height
    );

    vk::raii::Image m_texture_image = nullptr;
    vk::raii::DeviceMemory m_texture_image_memory = nullptr;
    vk::raii::ImageView m_texture_image_view = nullptr;
    vk::raii::Sampler m_texture_sampler = nullptr;

    vk::raii::Buffer m_staging_buffer = nullptr;
    vk::raii::DeviceMemory m_staging_buffer_memory = nullptr;

    uint16_t m_width;
    uint16_t m_height;
};
} // namespace glimpse::renderer
