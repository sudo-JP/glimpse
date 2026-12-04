#pragma once

#include "av/video/types.hpp"
#include "av/video/video_decoder.hpp"
#include "utils/queue.hpp"
#include <cstdint>
#include <expected>
#include <stop_token>
#include <thread>

namespace glimpse::av::video {
class VideoPlayback {
public:
    static std::expected<std::unique_ptr<VideoPlayback>, std::string> new_video_playback(
        const std::string& filename,
        std::string texture_name,
        uint16_t texture_width,
        uint16_t texture_height
    );

    VideoPlayback(const VideoPlayback&) = delete;
    VideoPlayback& operator=(const VideoPlayback&) = delete;
    VideoPlayback(VideoPlayback&&) = delete;
    VideoPlayback& operator=(VideoPlayback&&) = delete;

    ~VideoPlayback(); 

    std::optional<VideoFrame> get_frame();
    const std::string get_texture_name() const; 
private:
    explicit VideoPlayback(
        VideoDecoder&& video_decoder
    ); 

    void decode_loop(std::stop_token stoken);

    VideoDecoder m_video_decoder;
    utils::ConcurrentQueue<VideoFrame> m_video_frame_queue;
    std::jthread m_jthread;
};
 
} // namespace glimpse::av::video
