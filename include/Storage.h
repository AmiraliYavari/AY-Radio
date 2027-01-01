#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "Config.h"

struct RadioSettings {
    uint16_t frequency = Config::DEFAULT_FREQUENCY;
    uint8_t volume = Config::DEFAULT_VOLUME;
    bool muted = false;
    uint8_t favoriteCount = 0;
    uint16_t favorites[Config::MAX_FAVORITES] = {};

    bool alarmEnabled = false;
    uint8_t alarmHour = 7;
    uint8_t alarmMinute = 0;
    uint16_t alarmFrequency = Config::DEFAULT_FREQUENCY;
};

class Storage {
public:
    bool begin();
    RadioSettings load();

    void scheduleSave(const RadioSettings& settings, uint32_t now);
    bool update(uint32_t now);
    bool saveNow();

    bool available() const { return available_; }

private:
    Preferences preferences_;
    RadioSettings pendingSettings_;
    uint32_t lastChangeAt_ = 0;
    bool available_ = false;
    bool dirty_ = false;
};
