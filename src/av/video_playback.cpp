#include "video_playback.hpp"
#include "utils/queue.hpp"
#include <stop_token>
#include <thread>

namespace glimpse::av {
std::expected<VideoPlayback, std::string> VideoPlayback::new_video_playback(
    const std::string& filename,
    std::string texture_name
) {
    auto video_decoder_res = VideoDecoder::new_video_decoder(filename, std::move(texture_name));
    if (!video_decoder_res) return std::unexpected(std::move(video_decoder_res).error());

    auto queue = std::make_unique<utils::ConcurrentQueue<VideoFrame>>(128);

    return VideoPlayback(
        std::move(*video_decoder_res),
        std::move(queue)
    );

}

VideoPlayback::VideoPlayback(
    av::VideoDecoder video_decoder,
    std::unique_ptr<utils::ConcurrentQueue<VideoFrame>> video_frame_queue
) : m_video_decoder(std::move(video_decoder)),
m_video_frame_queue(std::move(video_frame_queue)) {
    auto *queue_ptr = m_video_frame_queue.get();

    m_jthread = std::jthread([queue_ptr](std::stop_token stoken) {
        while (!stoken.stop_requested()) {
        
        }
    });
}

} // namespace glimpse::av
