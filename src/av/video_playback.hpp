#pragma once

#include "av/types.hpp"
#include "av/video_decoder.hpp"
#include "utils/queue.hpp"
#include <expected>
#include <memory>
#include <thread>

namespace glimpse::av {
class VideoPlayback {
public:
    static std::expected<VideoPlayback, std::string> new_video_playback(
        const std::string& filename,
        std::string texture_name
    );
private:
    VideoPlayback(
        av::VideoDecoder video_decoder,
        std::unique_ptr<utils::ConcurrentQueue<VideoFrame>> video_frame_queue
    ); 
    av::VideoDecoder m_video_decoder;
    std::unique_ptr<utils::ConcurrentQueue<VideoFrame>> m_video_frame_queue;
    std::jthread m_jthread;
};
 
} // namespace glimpse::av
