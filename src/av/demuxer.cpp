#include "demuxer.hpp"
#include <cstddef>
#include <utility>

namespace glimpse::av {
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
        video_width,
        video_height,
        std::move(decoder)
    );
}

std::expected<video::VideoFrame, Demuxer::NextFrameError> Demuxer::next_frame() {
    while (true) {
        auto& decoder = *m_video_decoder;
        const int ret = avcodec_receive_frame(decoder.m_codec.get(), decoder.m_av_frame.get());
        if (ret == 0) {
            video::VideoFrame frame{
                .width = m_video_width,
                .height = m_video_height,
                .linesize = static_cast<int>(m_video_width) * 4,
                .pixels = std::vector<uint8_t>(
                    static_cast<std::size_t>(m_video_width) * m_video_height * 4
                )
            };
            uint8_t* dest_data[4] = {frame.pixels.data(), nullptr, nullptr, nullptr};
            int dest_linesize[4] = {frame.linesize, 0, 0, 0};
            sws_scale(
                decoder.m_sws_ctx.get(),
                decoder.m_av_frame->data,
                decoder.m_av_frame->linesize,
                0,
                decoder.m_codec->height,
                dest_data,
                dest_linesize
            );
            av_frame_unref(decoder.m_av_frame.get());
            return frame;
        }
        if (ret == AVERROR_EOF) {
            return std::unexpected(NextFrameError::EndOfFile);
        }
        if (ret != AVERROR(EAGAIN)) {
            return std::unexpected(NextFrameError::ReadError);
        }

        if (m_video_flushing) return std::unexpected(NextFrameError::EndOfFile);

        const int read_result = av_read_frame(m_format_ctx.get(), m_packet.get());
        if (read_result == AVERROR_EOF) {
            m_video_flushing = true;
            avcodec_send_packet(decoder.m_codec.get(), nullptr);
            continue;
        }
        if (read_result < 0) {
            av_packet_unref(m_packet.get());
            return std::unexpected(NextFrameError::ReadError);
        }
        if (m_packet->stream_index != m_video_stream_idx) {
            av_packet_unref(m_packet.get());
            continue;
        }

        const int send_result = avcodec_send_packet(decoder.m_codec.get(), m_packet.get());
        av_packet_unref(m_packet.get());
        if (send_result < 0) return std::unexpected(NextFrameError::ReadError);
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
    uint16_t video_width,
    uint16_t video_height,
    std::unique_ptr<video::VideoDecoder> video_decoder
) : m_format_ctx(std::move(format_ctx)),
    m_packet(std::move(packet)),
    m_video_stream_idx(video_stream_idx),
    m_video_width(video_width),
    m_video_height(video_height),
    m_video_decoder(std::move(video_decoder))
{}
} // namespace glimpse::av
