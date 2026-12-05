#pragma once
#include <AL/al.h>
#include <AL/al.h>
#include <AL/alc.h>
#include <expected>
#include <memory>
#include <string>

namespace glimpse::av::audio {
struct ALCDeviceDeleter {
    void operator()(ALCdevice* device) const noexcept;
};

struct ALCContextDeleter {
    void operator()(ALCcontext *context) const noexcept;
};

class OpenALContext {
public:
    using ContextPtr = std::unique_ptr<ALCcontext, ALCContextDeleter>;
    using DevicePtr = std::unique_ptr<ALCdevice, ALCDeviceDeleter>;

    std::expected<OpenALContext, std::string> new_openal_context();
private:
    OpenALContext(
        DevicePtr device,
        ContextPtr context
    );
    ContextPtr m_context;
    DevicePtr m_device;
};
} // namespace::av::audio
