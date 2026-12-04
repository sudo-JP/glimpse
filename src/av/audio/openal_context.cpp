#include "openal_context.hpp"
#include <alc.h>
#include <memory>
#include <utility>

namespace glimpse::av::audio {
    std::expected<OpenALContext, std::string> OpenALContext::new_openal_context() {
        std::unique_ptr<ALCdevice, decltype(&alcCloseDevice)> device{
            alcOpenDevice(nullptr),
            alcCloseDevice
        };
        if (!device) return std::unexpected("failed to open default device");

        std::unique_ptr<ALCcontext, decltype(&alcDestroyContext)> context{
            alcCreateContext(device.get(), nullptr),
            alcDestroyContext
        };

        return OpenALContext(
            std::move(device),
            std::move(context)
        );
    }

OpenALContext::OpenALContext(
    std::unique_ptr<ALCdevice, decltype(&alcCloseDevice)> device,
    std::unique_ptr<ALCcontext, decltype(&alcDestroyContext)> context
) : m_context(std::move(context)),
m_device(std::move(device)) {}

} // namespace::av::audio
