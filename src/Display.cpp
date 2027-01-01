#include "Display.h"

#include <cstdio>
#include "Config.h"

bool Display::begin() {
    display_.setI2CAddress(
        static_cast<uint8_t>(Config::ADDR_OLED << 1)
    );
    display_.begin();
    display_.setContrast(180);
    initialized_ = true;
    return initialized_;
}

void Display::render(const DisplayState& state) {
    if (!initialized_) {
        return;
    }

    display_.clearBuffer();
    display_.setFont(u8g2_font_6x10_tf);
    display_.drawStr(0, 10, "AY RADIO");

    if (!state.radioReady) {
        display_.setFont(u8g2_font_helvB12_tf);
        display_.drawStr(0, 34, "RADIO ERROR");
        display_.setFont(u8g2_font_6x10_tf);
        display_.drawStr(0, 51, state.message != nullptr
            ? state.message
            : "Check RDA5807M wiring");
        display_.sendBuffer();
        return;
    }

    char frequencyText[12] = {};
    std::snprintf(
        frequencyText,
        sizeof(frequencyText),
        "%u.%02u",
        static_cast<unsigned>(state.frequency / 100),
        static_cast<unsigned>(state.frequency % 100)
    );

    display_.drawStr(87, 10, "SIG");
    const uint8_t bars = static_cast<uint8_t>(
        (static_cast<uint16_t>(state.rssi) * 5U) / 128U
    );
    for (uint8_t index = 0; index < 5; ++index) {
        const uint8_t height = static_cast<uint8_t>(3 + index * 2);
        const uint8_t x = static_cast<uint8_t>(107 + index * 4);
        const uint8_t y = static_cast<uint8_t>(10 - height);
        if (index < bars) {
            display_.drawBox(x, y, 3, height);
        } else {
            display_.drawFrame(x, y, 3, height);
        }
    }

    display_.setFont(u8g2_font_helvB18_tf);
    display_.drawStr(0, 39, frequencyText);
    display_.setFont(u8g2_font_6x10_tf);
    display_.drawStr(83, 37, "MHz");

    if (state.muted) {
        display_.drawStr(0, 53, "MUTED");
    } else if (state.volumeMode) {
        char volumeText[16] = {};
        std::snprintf(
            volumeText,
            sizeof(volumeText),
            "VOLUME %u",
            static_cast<unsigned>(state.volume)
        );
        display_.drawStr(0, 53, volumeText);
    } else {
        char volumeText[16] = {};
        std::snprintf(
            volumeText,
            sizeof(volumeText),
            "VOL %u/12",
            static_cast<unsigned>(state.volume)
        );
        display_.drawStr(0, 53, volumeText);
    }

    if (state.autoScan) {
        display_.drawStr(76, 53, "AUTO SCAN");
    } else if (state.seeking) {
        display_.drawStr(86, 53, "SEEK...");
    } else {
        display_.drawStr(88, 53, state.stereo ? "STEREO" : "MONO");
    }

    if (state.message != nullptr) {
        display_.drawHLine(0, 56, 128);
        display_.drawStr(0, 63, state.message);
    }

    display_.sendBuffer();
}
