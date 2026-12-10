#include "video_decoder.hpp"

#include <memory>
#include <utility>

namespace glimpse::av::video {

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
