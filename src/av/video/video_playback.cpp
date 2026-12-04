#include "video_playback.hpp"
#include "utils/queue.hpp"
#include <print>
#include <stop_token>
#include <thread>

namespace glimpse::av::video {
std::expected<std::unique_ptr<VideoPlayback>, std::string> VideoPlayback::new_video_playback(
    const std::string& filename,
    std::string texture_name,
    uint16_t texture_width,
    uint16_t texture_height
) {
    auto video_decoder_res = VideoDecoder::new_video_decoder(
        filename, 
        std::move(texture_name),
        texture_width,
        texture_height
    );
    if (!video_decoder_res) return std::unexpected(std::move(video_decoder_res).error());

    auto video_decoder = std::move(video_decoder_res).value();

    return std::unique_ptr<VideoPlayback>(
        new VideoPlayback(std::move(video_decoder))
    );

}

VideoPlayback::VideoPlayback(
    VideoDecoder&& video_decoder
) : m_video_decoder(std::move(video_decoder)),
m_video_frame_queue(16) {

    m_jthread = std::jthread([this](std::stop_token stoken) {
        decode_loop(stoken);
    });
}

void VideoPlayback::decode_loop(std::stop_token stoken) {
    bool did_error = false;
    while (!stoken.stop_requested()) {
        auto frame_res = this->m_video_decoder.next_frame();
        if (!frame_res) {
            if (frame_res.error() == VideoDecoder::NextFrameError::EndOfFile) {
                // uhh the error will be used later when i make smth more proper
                auto reset_res = m_video_decoder.reset(); 
                if (!reset_res) {
                    std::println(stderr, "Failed to reset video: {}",
                        VideoDecoder::to_string(reset_res.error()));

                    did_error = true;
                    break;
                }
                continue;
            } 
            std::println(stderr, "Decoder fail: {}", VideoDecoder::to_string(std::move(frame_res).error()));
            did_error = true;
            break;
        } 
        if (!m_video_frame_queue.push(std::move(frame_res).value())) {
            break; 
        }
    }

    if (did_error)
    std::println(stderr, "Thread exiting because failure to reset video");
}

std::optional<VideoFrame> VideoPlayback::get_frame() {
    return m_video_frame_queue.try_pop();
}

const std::string VideoPlayback::get_texture_name() const {
    return m_video_decoder.get_texture_name();
}

VideoPlayback::~VideoPlayback() {
    m_jthread.request_stop();
    m_video_frame_queue.close();
}

} // namespace glimpse::av::video
