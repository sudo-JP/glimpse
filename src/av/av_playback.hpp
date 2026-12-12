#pragma once

#include "av/demuxer.hpp"
#include "av/types.hpp"
#include "utils/queue.hpp"
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <stop_token>
#include <thread>

namespace glimpse::av {
class AVPlayback {
public:
    static std::expected<std::unique_ptr<AVPlayback>, std::string> new_av_playback(
        const std::string& filename,
        std::string texture_name,
        uint16_t texture_width,
        uint16_t texture_height
    );

    AVPlayback(const AVPlayback&) = delete;
    AVPlayback& operator=(const AVPlayback&) = delete;
    AVPlayback(AVPlayback&&) = delete;
    AVPlayback& operator=(AVPlayback&&) = delete;

    ~AVPlayback(); 

    std::optional<video::VideoFrame> get_frame();
    const std::string get_texture_name() const; 
private:
    explicit AVPlayback(
        Demuxer&& demuxer 
    ); 

    void decode_loop(std::stop_token stoken);

    Demuxer m_demuxer;
    utils::ConcurrentQueue<video::VideoFrame> m_video_frame_queue;
    std::jthread m_jthread;
};
} // namespace glimpse::av
