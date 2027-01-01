#pragma once

#include <Arduino.h>

enum class AudioSource : uint8_t {
    FM,
    Bluetooth
};

class AudioRouter {
public:
    void begin();
    bool select(AudioSource source, bool bluetoothAvailable);
    AudioSource source() const { return source_; }

private:
    AudioSource source_ = AudioSource::FM;
};
