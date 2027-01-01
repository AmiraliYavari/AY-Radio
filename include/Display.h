#pragma once

#include <Arduino.h>
#include <U8g2lib.h>

struct DisplayState {
    uint16_t frequency = 0;
    uint8_t volume = 0;
    uint8_t rssi = 0;
    bool radioReady = false;
    bool stereo = false;
    bool muted = false;
    bool volumeMode = false;
    bool seeking = false;
    bool autoScan = false;
    const char* message = nullptr;
};

class Display {
public:
    bool begin();
    void render(const DisplayState& state);

private:
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C display_{
        U8G2_R0,
        U8X8_PIN_NONE
    };
    bool initialized_ = false;
};
