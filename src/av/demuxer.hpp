#pragma once

#include "types.hpp"
#include "av/video/video_decoder.hpp"
#include <cstdint>
#include <expected>
#include <memory>
#include <string>
#include <string_view>

extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
}

namespace glimpse::av {
struct AVFormatContextDeleter {
    void operator()(AVFormatContext* ctx) const { if (ctx) avformat_close_input(&ctx); }
};

struct AVPacketDeleter {
    void operator()(AVPacket* packet) const { if (packet) av_packet_free(&packet); }
};

class Demuxer {
public:
    enum class NextFrameError {
        EndOfFile,
        ReadError,
        AllocationError,
    };

    using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;
    using AVPacketPtr = std::unique_ptr<AVPacket, AVPacketDeleter>;

    static std::expected<Demuxer, std::string> new_demuxer(
        const std::string& filename,
        uint16_t video_width,
        uint16_t video_height
    );

    // Video related stuff
    std::expected<video::VideoFrame, NextFrameError> next_frame();
    static std::string_view video_frame_to_string(NextFrameError err) noexcept;

    std::expected<void, NextFrameError> reset();
     
private:
    Demuxer(
        AVFormatContextPtr format_ctx,
        AVPacketPtr packet,
        int video_stream_idx,
        uint16_t video_width,
        uint16_t video_height,
        std::unique_ptr<video::VideoDecoder> video_decoder
    );

    AVFormatContextPtr m_format_ctx;
    AVPacketPtr m_packet;
    int m_video_stream_idx = -1;
    uint16_t m_video_width;
    uint16_t m_video_height;
    std::unique_ptr<video::VideoDecoder> m_video_decoder;
    bool m_video_flushing = false;
};
} // namespace glimpse::av
