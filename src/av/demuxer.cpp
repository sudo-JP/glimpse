#include "demuxer.hpp"

namespace glimpse::av {
std::expected<Demuxer, std::string> Demuxer::new_demuxer(
    const std::string& filename
) {
    AVFormatContext *raw_ctx = nullptr; 
    if (avformat_open_input(&raw_ctx, filename.c_str(), nullptr, nullptr) < 0) {
        return std::unexpected("could not open file");
    }
    auto format_ctx = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>(raw_ctx);

    if (avformat_find_stream_info(format_ctx.get(), nullptr) < 0) {
        return std::unexpected("could not find stream info");
    }

    return Demuxer(std::move(format_ctx));
}

std::expected<void, Demuxer::NextFrameError> Demuxer::reset() {
    int ret = av_seek_frame(m_format_ctx.get(), m_video_stream_idx, 0, AVSEEK_FLAG_BACKWARD);
    if (ret < 0) return std::unexpected(Demuxer::NextFrameError::ReadError);
    
    m_video_decoder.flush_buffers();

    m_video_flushing = false;
    return {};
}

std::string_view Demuxer::video_frame_to_string(NextFrameError err) noexcept {
    switch (err) {
        case NextFrameError::EndOfFile:       return "EndOfFile";
        case NextFrameError::ReadError:       return "ReadError";
        case NextFrameError::AllocationError: return "AllocationError";
    }
    return "Unknown";
}
} // namespace glimpse::av
