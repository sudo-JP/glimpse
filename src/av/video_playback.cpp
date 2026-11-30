#include "video_playback.hpp"
#include "utils/queue.hpp"
#include <stop_token>
#include <thread>

namespace glimpse::av {
std::expected<std::unique_ptr<VideoPlayback>, std::string> VideoPlayback::new_video_playback(
    const std::string& filename,
    std::string texture_name
) {
    auto video_decoder_res = VideoDecoder::new_video_decoder(filename, std::move(texture_name));
    if (!video_decoder_res) return std::unexpected(std::move(video_decoder_res).error());

    auto video_decoder = std::move(video_decoder_res).value();

    return std::unique_ptr<VideoPlayback>(
        new VideoPlayback(std::move(video_decoder))
    );

}

VideoPlayback::VideoPlayback(
    av::VideoDecoder&& video_decoder
) : m_video_decoder(std::move(video_decoder)),
m_video_frame_queue(128) {

    m_jthread = std::jthread([this](std::stop_token stoken) {
        decode_loop(stoken);
    });
}

void VideoPlayback::decode_loop(std::stop_token stoken) {
    while (!stoken.stop_requested()) {
        auto frame_res = this->m_video_decoder.next_frame();
        if (!frame_res) {
            // Prob print?
            continue; 
        }
        auto frame = std::move(frame_res).value();
        this->m_video_frame_queue.push(std::move(frame));
    }
}

std::optional<VideoFrame> VideoPlayback::get_frame() {
    return m_video_frame_queue.pop();
}

VideoPlayback::~VideoPlayback() {
    m_jthread.request_stop();
    //m_video_frame_queue.close();
}

} // namespace glimpse::av
