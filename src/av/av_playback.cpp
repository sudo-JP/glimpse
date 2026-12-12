#include "av_playback.hpp"
#include <memory>

namespace glimpse::av {
std::expected<std::unique_ptr<AVPlayback>, std::string> AVPlayback::new_av_playback(
    const std::string& filename,
    std::string texture_name,
    uint16_t texture_width,
    uint16_t texture_height
) {
    auto demuxer_res = Demuxer::new_demuxer(filename, texture_width, texture_width);
    if (!demuxer_res) return std::unexpected(std::move(demuxer_res).error());

    auto demuxer = std::move(demuxer_res).value();

    return std::unique_ptr<AVPlayback>(
        new AVPlayback(std::move(demuxer))
    );

}

AVPlayback::AVPlayback(
    Demuxer&& demuxer
) : m_demuxer(std::move(demuxer)),
m_video_frame_queue(16) {

    m_jthread = std::jthread([this](std::stop_token stoken) {
        decode_loop(stoken);
    });
}
} // namespace glimpse::av
