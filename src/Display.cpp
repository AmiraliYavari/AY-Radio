#include "Display.h"

#include <cstdio>
#include "Config.h"

namespace {
void drawPageTitle(U8G2& display, const char* title, const char* timeText) {
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(0, 10, title);
    if (timeText != nullptr && timeText[0] != '\0') {
        display.drawStr(96, 10, timeText);
    }
    display.drawHLine(0, 13, 128);
}

void drawFrequency(U8G2& display, uint16_t frequency, uint8_t baseline) {
    char value[12] = {};
    std::snprintf(
        value, sizeof(value), "%u.%02u",
        static_cast<unsigned>(frequency / 100),
        static_cast<unsigned>(frequency % 100)
    );
    display.setFont(u8g2_font_helvB18_tf);
    display.drawStr(0, baseline, value);
}

void drawSignal(U8G2& display, uint8_t rssi) {
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(84, 23, "SIG");
    const uint8_t bars = static_cast<uint8_t>(
        (static_cast<uint16_t>(rssi) * 5U) / 128U
    );
    for (uint8_t index = 0; index < 5; ++index) {
        const uint8_t height = static_cast<uint8_t>(3 + index * 2);
        const uint8_t x = static_cast<uint8_t>(104 + index * 4);
        const uint8_t y = static_cast<uint8_t>(22 - height);
        if (index < bars) {
            display.drawBox(x, y, 3, height);
        } else {
            display.drawFrame(x, y, 3, height);
        }
    }
}

const char* sourceName(AudioSource source) {
    return source == AudioSource::Bluetooth ? "BLUETOOTH" : "FM";
}
}

bool Display::begin() {
    display_.setI2CAddress(
        static_cast<uint8_t>(Config::ADDR_OLED << 1)
    );
    display_.begin();
    display_.setContrast(180);
    initialized_ = true;
    return initialized_;
}

void Display::renderHome(const DisplayState& state) {
    drawPageTitle(display_, "AY RADIO  /  HOME", state.timeText);

    if (!state.radioReady) {
        display_.setFont(u8g2_font_helvB12_tf);
        display_.drawStr(0, 36, "RADIO OFFLINE");
        display_.setFont(u8g2_font_6x10_tf);
        display_.drawStr(0, 51, state.message != nullptr
            ? state.message
            : "Check tuner wiring");
        return;
    }

    drawSignal(display_, state.rssi);
    drawFrequency(display_, state.frequency, 43);
    display_.setFont(u8g2_font_6x10_tf);
    display_.drawStr(84, 43, "MHz");

    if (state.rds != nullptr && state.rds->hasStationName) {
        display_.drawStr(0, 54, state.rds->stationName);
    } else {
        display_.drawStr(0, 54, "FM RECEIVER");
    }

    char footer[28] = {};
    std::snprintf(
        footer, sizeof(footer), "%s %u/12",
        state.muted ? "MUTED" : "VOL",
        static_cast<unsigned>(state.volume)
    );
    display_.drawStr(0, 64, footer);

    const char* mode = state.autoScan
        ? "AUTO SCAN"
        : (state.seeking ? "SEEK..." : (state.stereo ? "STEREO" : "MONO"));
    display_.drawStr(76, 64, mode);
}

void Display::renderStations(const DisplayState& state) {
    drawPageTitle(display_, "STATION DIRECTORY", state.timeText);

    if (state.stations == nullptr || state.stations->count() == 0) {
        display_.setFont(u8g2_font_6x10_tf);
        display_.drawStr(0, 34, "No scan results yet");
        display_.drawStr(0, 50, "Hold SCAN to discover");
        return;
    }

    char header[24] = {};
    std::snprintf(
        header, sizeof(header), "%u stations  /  selected %u",
        static_cast<unsigned>(state.stations->count()),
        static_cast<unsigned>(state.stations->selectedIndex() + 1)
    );
    display_.setFont(u8g2_font_6x10_tf);
    display_.drawStr(0, 25, header);

    const int selected = state.stations->selectedIndex();
    const int count = state.stations->count();
    int start = selected - 1;
    if (start < 0) start = 0;
    if (start + 3 > count) start = count > 3 ? count - 3 : 0;

    for (int row = 0; row < 3; ++row) {
        const int index = start + row;
        const StationInfo* station = state.stations->at(
            static_cast<uint8_t>(index)
        );
        if (station == nullptr) continue;

        const uint8_t y = static_cast<uint8_t>(38 + row * 12);
        if (index == selected) {
            display_.drawBox(0, y - 9, 128, 11);
            display_.setDrawColor(0);
        }

        char frequency[10] = {};
        std::snprintf(
            frequency, sizeof(frequency), "%u.%02u",
            static_cast<unsigned>(station->frequency / 100),
            static_cast<unsigned>(station->frequency % 100)
        );
        display_.setFont(u8g2_font_6x10_tf);
        display_.drawStr(3, y, frequency);
        display_.drawStr(48, y, station->name[0] != '\0'
            ? station->name
            : "UNKNOWN");
        char signal[6] = {};
        std::snprintf(signal, sizeof(signal), "%u",
            static_cast<unsigned>(station->rssi));
        display_.drawStr(112, y, signal);

        if (index == selected) {
            display_.setDrawColor(1);
        }
    }
}

void Display::renderRds(const DisplayState& state) {
    drawPageTitle(display_, "RDS INFORMATION", state.timeText);
    display_.setFont(u8g2_font_6x10_tf);

    if (state.rds == nullptr ||
        (!state.rds->hasStationName && !state.rds->hasRadioText)) {
        display_.drawStr(0, 34, "Waiting for RDS data...");
        display_.drawStr(0, 50, "Signal and station matter");
        return;
    }

    display_.setFont(u8g2_font_helvB12_tf);
    display_.drawStr(0, 31, state.rds->hasStationName
        ? state.rds->stationName
        : "UNKNOWN");
    display_.setFont(u8g2_font_6x10_tf);

    char programType[20] = {};
    std::snprintf(programType, sizeof(programType), "PTY %u  PI %04X",
        static_cast<unsigned>(state.rds->programType),
        static_cast<unsigned>(state.rds->programId));
    display_.drawStr(0, 43, programType);

    display_.drawStr(0, 56, state.rds->hasRadioText
        ? state.rds->radioText
        : "No RadioText");
}

void Display::renderSystem(const DisplayState& state) {
    drawPageTitle(display_, "SYSTEM STATUS", state.timeText);
    display_.setFont(u8g2_font_6x10_tf);

    display_.drawStr(0, 25, state.wifiConnected
        ? "Wi-Fi: CONNECTED"
        : "Wi-Fi: OFFLINE");

    char bluetooth[28] = {};
    std::snprintf(
        bluetooth, sizeof(bluetooth), "Bluetooth: %s",
        state.bluetoothConnected ? "CONNECTED" :
        (state.bluetoothEnabled ? "READY" : "DISABLED")
    );
    display_.drawStr(0, 37, bluetooth);

    char alarm[24] = {};
    std::snprintf(
        alarm, sizeof(alarm), "Alarm: %s %02u:%02u",
        state.alarmEnabled ? "ON" : "OFF",
        static_cast<unsigned>(state.alarmHour),
        static_cast<unsigned>(state.alarmMinute)
    );
    display_.drawStr(0, 49, alarm);

    char sleep[24] = {};
    if (state.sleepRemainingSeconds > 0) {
        std::snprintf(
            sleep, sizeof(sleep), "Sleep: %lu min",
            static_cast<unsigned long>(
                (state.sleepRemainingSeconds + 59U) / 60U
            )
        );
    } else {
        std::snprintf(sleep, sizeof(sleep), "Sleep: OFF");
    }
    display_.drawStr(0, 61, sleep);
}

void Display::render(const DisplayState& state) {
    if (!initialized_) {
        return;
    }

    display_.clearBuffer();
    display_.setDrawColor(1);

    switch (state.page) {
        case DisplayPage::Home:
            renderHome(state);
            break;
        case DisplayPage::Stations:
            renderStations(state);
            break;
        case DisplayPage::Rds:
            renderRds(state);
            break;
        case DisplayPage::System:
            renderSystem(state);
            break;
        default:
            renderHome(state);
            break;
    }

    if (state.message != nullptr && state.page != DisplayPage::System) {
        display_.setDrawColor(0);
        display_.drawBox(0, 53, 128, 11);
        display_.setDrawColor(1);
        display_.setFont(u8g2_font_6x10_tf);
        display_.drawStr(0, 63, state.message);
    }

    display_.sendBuffer();
}
