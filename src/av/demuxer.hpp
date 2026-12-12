#pragma once

#include "av/audio/audio_decoder.hpp"
#include "types.hpp"
#include "av/video/video_decoder.hpp"
#include <cstdint>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
}

namespace glimpse::av {
struct AVFormatContextDeleter {
    void operator()(AVFormatContext* ctx) const noexcept;
};

struct AVPacketDeleter {
    void operator()(AVPacket* packet) const noexcept;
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
    std::expected<std::vector<video::VideoFrame>, NextFrameError> next_frames();
    static std::string_view video_frame_to_string(NextFrameError err) noexcept;

    std::expected<void, NextFrameError> reset();

    // Audio related stuff
     
private:
    Demuxer(
        AVFormatContextPtr format_ctx,
        AVPacketPtr packet,
        int video_stream_idx,
        std::unique_ptr<video::VideoDecoder> video_decoder
    );

    // Video
    AVFormatContextPtr m_format_ctx;
    AVPacketPtr m_packet;
    int m_video_stream_idx = -1;
    std::unique_ptr<video::VideoDecoder> m_video_decoder;
    bool m_video_flushing = false;

    // Audio
    std::unique_ptr<audio::AudioDecoder> m_audio_decoder;
};
} // namespace glimpse::av
