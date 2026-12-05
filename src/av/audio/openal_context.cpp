#include "openal_context.hpp"
#include <alc.h>
#include <utility>

namespace glimpse::av::audio {
void ALCDeviceDeleter::operator()(ALCdevice *device) const noexcept {
    if (device) alcCloseDevice(device);
}


void ALCContextDeleter::operator()(ALCcontext *context) const noexcept {
    if (context) {
        if (alcGetCurrentContext() == context) {
            alcMakeContextCurrent(nullptr);
        }
        alcDestroyContext(context);
    }
}

std::expected<OpenALContext, std::string> OpenALContext::new_openal_context() {
    DevicePtr device(alcOpenDevice(nullptr));

    if (!device) return std::unexpected("failed to open default device");

    ContextPtr context(alcCreateContext(device.get(), nullptr));
    if (!context || !alcMakeContextCurrent(context.get()))  {
        return std::unexpected("failed to create or activate audio context");
    }

    return OpenALContext(
        std::move(device),
        std::move(context)
    );
}

OpenALContext::OpenALContext(
    DevicePtr device,
    ContextPtr context
) : m_context(std::move(context)),
m_device(std::move(device)) {}

} // namespace::av::audio
