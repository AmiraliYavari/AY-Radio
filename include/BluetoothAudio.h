#pragma once

#include <Arduino.h>
#include "Config.h"

class BluetoothAudio {
public:
    bool begin();
    void update();
    bool enabled() const;
    bool connected() const;
    void setVolume(uint8_t volume);

private:
#if AY_ENABLE_BLUETOOTH
    static void onAudioData(const uint8_t* data, uint32_t length);
    static BluetoothAudio* instance_;
    class Impl;
    Impl* impl_ = nullptr;
#endif
    bool started_ = false;
};
