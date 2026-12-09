#pragma once

#include "types.hpp"
#include "av/audio/audio_decoder.hpp"
#include "av/video/video_decoder.hpp"
#include <expected>
#include <memory>
#include <string>

extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
    #include <libswscale/swscale.h>
}

namespace glimpse::av {
struct AVFormatContextDeleter {
    void operator()(AVFormatContext* ctx) const { if (ctx) avformat_close_input(&ctx); }
};

class Demuxer {
public:
    enum class NextFrameError {
        EndOfFile,
        ReadError,
        AllocationError,
    };

    using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;

    static std::expected<Demuxer, std::string> new_demuxer(
        const std::string& filename
    );

    // Video related stuff
    std::expected<video::VideoFrame, NextFrameError> next_frame();
    static std::string_view video_frame_to_string(NextFrameError err) noexcept;

    std::expected<void, NextFrameError> reset();
     
private:
    Demuxer(
        AVFormatContextPtr format_ctx
    );

    // Video
    AVFormatContextPtr m_format_ctx;
    int m_video_stream_idx;
    bool m_video_flushing;

    video::VideoDecoder m_video_decoder;
    audio::AudioDecoder m_audio_decoder; 
};
} // namespace glimpse::av
