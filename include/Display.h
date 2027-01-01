#pragma once

#include <Arduino.h>
#include <U8g2lib.h>

#include "AudioRouter.h"
#include "Rds.h"
#include "StationManager.h"

enum class DisplayPage : uint8_t {
    Home,
    Stations,
    Rds,
    System
};

struct DisplayState {
    DisplayPage page = DisplayPage::Home;
    uint16_t frequency = 0;
    uint8_t volume = 0;
    uint8_t rssi = 0;
    bool radioReady = false;
    bool stereo = false;
    bool muted = false;
    bool volumeMode = false;
    bool seeking = false;
    bool autoScan = false;

    bool wifiConnected = false;
    bool bluetoothEnabled = false;
    bool bluetoothConnected = false;
    AudioSource audioSource = AudioSource::FM;

    bool alarmEnabled = false;
    uint8_t alarmHour = 7;
    uint8_t alarmMinute = 0;
    uint32_t sleepRemainingSeconds = 0;

    const char* timeText = nullptr;
    const char* message = nullptr;
    const RdsData* rds = nullptr;
    const StationManager* stations = nullptr;
};

class Display {
public:
    bool begin();
    void render(const DisplayState& state);

private:
    void renderHome(const DisplayState& state);
    void renderStations(const DisplayState& state);
    void renderRds(const DisplayState& state);
    void renderSystem(const DisplayState& state);

    U8G2_SSD1306_128X64_NONAME_F_HW_I2C display_{
        U8G2_R0,
        U8X8_PIN_NONE
    };
    bool initialized_ = false;
};
