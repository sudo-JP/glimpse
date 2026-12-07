#pragma once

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
    using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;

    static std::expected<Demuxer, std::string> new_demuxer(
        const std::string& filename
    );

     
private:
    Demuxer(
        AVFormatContextPtr format_ctx
    );

    AVFormatContextPtr m_format_ctx;

    video::VideoDecoder m_video_decoder;
    audio::AudioDecoder m_audio_decoder; 
};
} // namespace glimpse::av
