#include "demuxer.hpp"
#include <utility>

namespace glimpse::av {
void AVFormatContextDeleter::operator()(AVFormatContext* ctx) const noexcept {
    if (ctx) avformat_close_input(&ctx);
}

void AVPacketDeleter::operator()(AVPacket* packet) const noexcept {
    if (packet) av_packet_free(&packet);
}

std::expected<Demuxer, std::string> Demuxer::new_demuxer(
    const std::string& filename,
    uint16_t video_width,
    uint16_t video_height
) {
    AVFormatContext *raw_ctx = nullptr; 
    if (avformat_open_input(&raw_ctx, filename.c_str(), nullptr, nullptr) < 0) {
        return std::unexpected("could not open file");
    }
    auto format_ctx = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>(raw_ctx);

    if (avformat_find_stream_info(format_ctx.get(), nullptr) < 0) {
        return std::unexpected("could not find stream info");
    }

    const int video_stream_idx = av_find_best_stream(
        format_ctx.get(),
        AVMEDIA_TYPE_VIDEO,
        -1,
        -1,
        nullptr,
        0
    );
    if (video_stream_idx < 0) {
        return std::unexpected("could not find video stream");
    }

    auto packet = AVPacketPtr(av_packet_alloc());
    if (!packet) {
        return std::unexpected("could not allocate packet");
    }

    auto decoder_result = video::VideoDecoder::new_video_decoder(
        *format_ctx->streams[video_stream_idx]->codecpar,
        video_width,
        video_height
    );
    if (!decoder_result) {
        return std::unexpected(std::move(decoder_result).error());
    }
    auto decoder = std::make_unique<video::VideoDecoder>(
        std::move(decoder_result).value()
    );

    return Demuxer(
        std::move(format_ctx),
        std::move(packet),
        video_stream_idx,
        std::move(decoder)
    );
}

std::expected<std::vector<video::VideoFrame>, Demuxer::NextFrameError> Demuxer::next_frames() {
    while (true) {
        if (m_video_flushing) return std::unexpected(NextFrameError::EndOfFile);

        const int read_result = av_read_frame(m_format_ctx.get(), m_packet.get());
        if (read_result == AVERROR_EOF) {
            auto frames = m_video_decoder->flush();
            if (!frames) return std::unexpected(NextFrameError::ReadError);
            m_video_flushing = true;
            if (frames->empty()) return std::unexpected(NextFrameError::EndOfFile);
            return std::move(frames).value();
        }
        if (read_result < 0) {
            av_packet_unref(m_packet.get());
            return std::unexpected(NextFrameError::ReadError);
        }
        if (m_packet->stream_index != m_video_stream_idx) {
            av_packet_unref(m_packet.get());
            continue;
        }

        auto frames = m_video_decoder->decode_packet(*m_packet);
        av_packet_unref(m_packet.get());
        if (!frames) return std::unexpected(NextFrameError::ReadError);
        if (!frames->empty()) return std::move(frames).value();
    }
}

std::expected<void, Demuxer::NextFrameError> Demuxer::reset() {
    int ret = av_seek_frame(m_format_ctx.get(), m_video_stream_idx, 0, AVSEEK_FLAG_BACKWARD);
    if (ret < 0) return std::unexpected(Demuxer::NextFrameError::ReadError);

    av_packet_unref(m_packet.get());
    m_video_decoder->flush_buffers();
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

Demuxer::Demuxer(
    AVFormatContextPtr format_ctx,
    AVPacketPtr packet,
    int video_stream_idx,
    std::unique_ptr<video::VideoDecoder> video_decoder
) : m_format_ctx(std::move(format_ctx)),
    m_packet(std::move(packet)),
    m_video_stream_idx(video_stream_idx),
    m_video_decoder(std::move(video_decoder))
{}
} // namespace glimpse::av
