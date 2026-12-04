#pragma once
#include <AL/al.h>
#include <AL/al.h>
#include <AL/alc.h>
#include <expected>
#include <memory>
#include <string>

namespace glimpse::av::audio {
class OpenALContext {
public:
    std::expected<OpenALContext, std::string> new_openal_context();
private:
    OpenALContext(
        std::unique_ptr<ALCdevice, decltype(&alcCloseDevice)> device,
        std::unique_ptr<ALCcontext, decltype(&alcDestroyContext)> context
    );
    std::unique_ptr<ALCcontext, decltype(&alcDestroyContext)> m_context;
    std::unique_ptr<ALCdevice, decltype(&alcCloseDevice)> m_device;
};
} // namespace::av::audio
