#include "audio_buffer.hpp"
#include <al.h>
#include <expected>
#include <utility>

namespace glimpse::av::audio {
std::expected<AudioBuffer, std::string> AudioBuffer::new_audio_buffer(
    ALenum format,
    std::span<const std::int16_t> pcm_data,
    ALsizei sample_rate
) {
    // Clear any error
    alGetError();

    ALuint id = 0;
    alGenBuffers(1, &id);
    if (alGetError() != AL_NO_ERROR || id == 0) {
        return std::unexpected("failed to generate OpenAL buffer");
    }

    AudioBuffer buffer(id);
    alBufferData(
        buffer.m_id, 
        format, 
        pcm_data.data(), 
        static_cast<ALsizei>(pcm_data.size_bytes()), 
        sample_rate
    );

    if (alGetError() != AL_NO_ERROR) {
    return std::unexpected("failed to upload pcm data to OpenAL buffer");
    }

    return buffer;
}

AudioBuffer::~AudioBuffer() {
    if (m_id != 0) alDeleteBuffers(1, &m_id);
}

AudioBuffer::AudioBuffer(AudioBuffer&& other) noexcept 
: m_id(std::exchange(other.m_id, 0)) {}

AudioBuffer& AudioBuffer::operator=(AudioBuffer&& other) noexcept {
    if (this != &other) {
        if (m_id != 0) {
            alDeleteBuffers(1, &m_id);
        }
        m_id = std::exchange(other.m_id, 1);
    }
    return *this;
}


[[nodiscard]] ALuint AudioBuffer::id() const noexcept {
    return m_id;
}
} // namespace glimpse::av::audio
