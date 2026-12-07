#pragma once

#include <al.h>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
namespace glimpse::av::audio {
class AudioBuffer {
public:
    static std::expected<AudioBuffer, std::string> new_audio_buffer(
        ALenum format,
        std::span<const std::int16_t> pcm_data,
        ALsizei sample_rate
    );

    ~AudioBuffer();
    AudioBuffer(const AudioBuffer&) = delete;
    AudioBuffer& operator=(const AudioBuffer&) = delete;
    AudioBuffer& operator=(AudioBuffer&& other) noexcept;
    AudioBuffer(AudioBuffer&& other) noexcept;

    [[nodiscard]] ALuint id() const noexcept;
private:
    explicit AudioBuffer(ALuint id) noexcept;
    ALuint m_id = 0;
};
} // namespace glimpse::av::audio
