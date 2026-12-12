#include "video_decoder.hpp"

#include <iterator>
#include <memory>
#include <utility>
#include <vector>

namespace glimpse::av::video {
void AVCodecContextDeleter::operator()(AVCodecContext* ctx) const noexcept {
    if (ctx) avcodec_free_context(&ctx);
}

void SwsContextDeleter::operator()(SwsContext* ctx) const noexcept {
    if (ctx) sws_freeContext(ctx);
}

void AVFrameDeleter::operator()(AVFrame* frame) const noexcept {
    if (frame) av_frame_free(&frame);
}

std::expected<VideoDecoder, std::string> VideoDecoder::new_video_decoder(
    const AVCodecParameters& codec_parameters,
    uint16_t width,
    uint16_t height
) {
    const auto codec = avcodec_find_decoder(codec_parameters.codec_id);
    if (!codec) return std::unexpected("could not find video decoder");

    auto codec_ctx = std::unique_ptr<AVCodecContext, AVCodecContextDeleter>(
        avcodec_alloc_context3(codec)
    );
    if (!codec_ctx) return std::unexpected("could not allocate codec context");

    if (avcodec_parameters_to_context(codec_ctx.get(), &codec_parameters) < 0) {
        return std::unexpected("failed to copy codec parameters to context");
    }
    if (avcodec_open2(codec_ctx.get(), codec, nullptr) < 0) {
        return std::unexpected("failed to open codec");
    }

    auto sws_ctx = std::unique_ptr<SwsContext, SwsContextDeleter>(
        sws_getContext(
            codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
            width, height, AV_PIX_FMT_RGBA,
            SWS_BILINEAR, nullptr, nullptr, nullptr
        )
    );
    if (!sws_ctx) return std::unexpected("could not create sws context");

    auto frame = std::unique_ptr<AVFrame, AVFrameDeleter>(av_frame_alloc());
    if (!frame) return std::unexpected("failed to allocate av frame");

    return VideoDecoder(
        AVContext{std::move(codec_ctx), std::move(sws_ctx)},
        std::move(frame),
        width,
        height
    );
}

void VideoDecoder::flush_buffers() {
    avcodec_flush_buffers(m_codec.get());
}

std::expected<std::vector<VideoFrame>, VideoDecoder::DecodeError> VideoDecoder::flush() {
    std::vector<VideoFrame> frames;

    while (true) {
        const int ret = avcodec_send_packet(m_codec.get(), nullptr);
        if (ret == 0) break;
        if (ret == AVERROR_EOF) return frames;
        if (ret != AVERROR(EAGAIN)) {
            return std::unexpected(DecodeError::FailToSendPacket);
        }

        auto received = receive_frames(false);
        if (!received) return std::unexpected(received.error());
        if (received->empty()) {
            return std::unexpected(DecodeError::FailDecodePacket);
        }
        frames.insert(
            frames.end(),
            std::make_move_iterator(received->begin()),
            std::make_move_iterator(received->end())
        );
    }

    auto received = receive_frames(true);
    if (!received) return std::unexpected(received.error());
    frames.insert(
        frames.end(),
        std::make_move_iterator(received->begin()),
        std::make_move_iterator(received->end())
    );
    return frames;
}

std::expected<
    std::vector<VideoFrame>, VideoDecoder::DecodeError
> VideoDecoder::decode_packet(const AVPacket& packet) {
    std::vector<VideoFrame> frames;

    while (true) {
        const int ret = avcodec_send_packet(m_codec.get(), &packet);
        if (ret == 0) break;
        if (ret != AVERROR(EAGAIN)) {
            return std::unexpected(DecodeError::FailToSendPacket);
        }

        auto received = receive_frames(false);
        if (!received) return std::unexpected(received.error());
        if (received->empty()) {
            return std::unexpected(DecodeError::FailDecodePacket);
        }
        frames.insert(
            frames.end(),
            std::make_move_iterator(received->begin()),
            std::make_move_iterator(received->end())
        );
    }

    auto received = receive_frames(false);
    if (!received) return std::unexpected(received.error());
    frames.insert(
        frames.end(),
        std::make_move_iterator(received->begin()),
        std::make_move_iterator(received->end())
    );
    return frames;
}

std::expected<std::vector<VideoFrame>, VideoDecoder::DecodeError>
VideoDecoder::receive_frames(bool expect_eof) {
    std::vector<VideoFrame> frames;
    while (true) {
        const int ret = avcodec_receive_frame(m_codec.get(), m_av_frame.get());
        if (ret == AVERROR(EAGAIN)) {
            if (expect_eof) return std::unexpected(DecodeError::FailDecodePacket);
            return frames;
        }
        if (ret == AVERROR_EOF) {
            if (expect_eof) return frames;
            return std::unexpected(DecodeError::FailDecodePacket);
        }
        if (ret < 0) return std::unexpected(DecodeError::FailDecodePacket);

        VideoFrame frame{
            .width = m_width,
            .height = m_height,
            .linesize = static_cast<int>(m_width) * 4,
            .pixels = std::vector<uint8_t>(
                static_cast<std::size_t>(m_width) * m_height * 4
            )
        };
        uint8_t* dest_data[4] = {frame.pixels.data(), nullptr, nullptr, nullptr};
        int dest_linesize[4] = {frame.linesize, 0, 0, 0};
        const int rows = sws_scale(
            m_sws_ctx.get(),
            m_av_frame->data,
            m_av_frame->linesize,
            0,
            m_codec->height,
            dest_data,
            dest_linesize
        );
        av_frame_unref(m_av_frame.get());
        if (rows != m_height) {
            return std::unexpected(DecodeError::FailDecodePacket);
        }
        frames.push_back(std::move(frame));
    }
}

VideoDecoder::VideoDecoder(
    AVContext ctx,
    std::unique_ptr<AVFrame, AVFrameDeleter> frame,
    uint16_t width,
    uint16_t height
) : m_codec(std::move(ctx.codec)),
    m_sws_ctx(std::move(ctx.sws_ctx)),
    m_av_frame(std::move(frame)),
    m_width(width),
    m_height(height)
{}
} // namespace glimpse::av::video
