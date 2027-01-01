#pragma once

#include <stdint.h>

// Hardware-specific volume/mute API. Radio implements this interface.
class IVolumeOutput {
public:
    virtual ~IVolumeOutput() = default;
    virtual void setOutputVolume(uint8_t volume) = 0;
    virtual void setOutputMute(bool muted) = 0;
};

class Audio {
public:
    void begin(IVolumeOutput* output, uint8_t initialVolume, bool initiallyMuted);

    void setVolume(uint8_t volume);
    void volumeUp();
    void volumeDown();
    void setMuted(bool muted);
    void toggleMute();

    uint8_t volume() const { return volume_; }
    bool muted() const { return muted_; }

private:
    void apply();

    IVolumeOutput* output_ = nullptr;
    uint8_t volume_ = 0;
    bool muted_ = false;
};
