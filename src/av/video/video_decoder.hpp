#pragma once

#include <cstdint>
#include <expected>
#include <memory>
#include <string>
#include <vector>
#include "av/types.hpp"

extern "C" {
    #include <libavcodec/packet.h>
    #include <libavcodec/avcodec.h>
    #include <libswscale/swscale.h>
}

namespace glimpse::av {
class Demuxer;
}

namespace glimpse::av::video {
struct AVCodecContextDeleter {
    void operator()(AVCodecContext* ctx) const noexcept;
};

struct SwsContextDeleter {
    void operator()(SwsContext* ctx) const noexcept;
};

struct AVFrameDeleter {
    void operator()(AVFrame* frame) const noexcept;
};

class VideoDecoder {
public:
    enum class DecodeError {
        FailDecodePacket,
        FailToSendPacket
    };

    static std::expected<VideoDecoder, std::string> new_video_decoder(
        const AVCodecParameters& codec_parameters,
        uint16_t width,
        uint16_t height
    );

    void flush_buffers();
    std::expected<std::vector<VideoFrame>, DecodeError> flush();

    std::expected<std::vector<VideoFrame>, DecodeError> decode_packet(const AVPacket& packet);

private:
    struct AVContext {
        std::unique_ptr<AVCodecContext, AVCodecContextDeleter> codec;
        std::unique_ptr<SwsContext, SwsContextDeleter> sws_ctx;
    };

    std::expected<std::vector<VideoFrame>, DecodeError> receive_frames(bool expect_eof);

    VideoDecoder(
        AVContext ctx,
        std::unique_ptr<AVFrame, AVFrameDeleter> frame,
        uint16_t width,
        uint16_t height
    );

    std::unique_ptr<AVCodecContext, AVCodecContextDeleter> m_codec;
    std::unique_ptr<SwsContext, SwsContextDeleter> m_sws_ctx;
    std::unique_ptr<AVFrame, AVFrameDeleter> m_av_frame;
    uint16_t m_width;
    uint16_t m_height;
};
} // namespace glimpse::av::video
