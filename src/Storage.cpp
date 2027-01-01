#include "Storage.h"

#include <cstdio>

#include <cstdio>

bool Storage::begin() {
    available_ = preferences_.begin("ay-radio", false);
    return available_;
}

RadioSettings Storage::load() {
    RadioSettings settings;

    if (!available_) {
        return settings;
    }

    settings.frequency = preferences_.getUShort(
        "freq", Config::DEFAULT_FREQUENCY
    );
    settings.volume = preferences_.getUChar(
        "vol", Config::DEFAULT_VOLUME
    );
    settings.muted = preferences_.getBool("mute", false);
    settings.alarmEnabled = preferences_.getBool("alarmOn", false);
    settings.alarmHour = preferences_.getUChar("alarmHour", 7);
    settings.alarmMinute = preferences_.getUChar("alarmMin", 0);
    settings.alarmFrequency = preferences_.getUShort(
        "alarmFreq", Config::DEFAULT_FREQUENCY
    );

    if (settings.frequency < Config::FM_MIN_FREQUENCY ||
        settings.frequency > Config::FM_MAX_FREQUENCY ||
        ((settings.frequency - Config::FM_REGISTER_BASE) % Config::FM_STEP) != 0) {
        settings.frequency = Config::DEFAULT_FREQUENCY;
    }

    if (settings.volume > Config::MAX_VOLUME) {
        settings.volume = Config::DEFAULT_VOLUME;
    }

    if (settings.alarmHour > 23) settings.alarmHour = 7;
    if (settings.alarmMinute > 59) settings.alarmMinute = 0;
    if (settings.alarmFrequency < Config::FM_MIN_FREQUENCY ||
        settings.alarmFrequency > Config::FM_MAX_FREQUENCY ||
        ((settings.alarmFrequency - Config::FM_REGISTER_BASE) % Config::FM_STEP) != 0) {
        settings.alarmFrequency = Config::DEFAULT_FREQUENCY;
    }

    for (uint8_t slot = 0; slot < Config::MAX_FAVORITES; ++slot) {
        char key[8] = {};
        std::snprintf(key, sizeof(key), "fav%u", static_cast<unsigned>(slot));
        const uint16_t favorite = preferences_.getUShort(key, 0);

        if (favorite >= Config::FM_MIN_FREQUENCY &&
            favorite <= Config::FM_MAX_FREQUENCY &&
            ((favorite - Config::FM_REGISTER_BASE) % Config::FM_STEP) == 0) {
            settings.favorites[settings.favoriteCount++] = favorite;
        }
    }

    return settings;
}

void Storage::scheduleSave(const RadioSettings& settings, uint32_t now) {
    pendingSettings_ = settings;
    lastChangeAt_ = now;
    dirty_ = true;
}

bool Storage::update(uint32_t now) {
    if (!available_ || !dirty_ ||
        now - lastChangeAt_ < Config::STORAGE_SAVE_DELAY_MS) {
        return false;
    }
    return saveNow();
}

bool Storage::saveNow() {
    if (!available_ || !dirty_) {
        return false;
    }

    bool success = true;
    success &= preferences_.putUShort("freq", pendingSettings_.frequency) > 0;
    success &= preferences_.putUChar("vol", pendingSettings_.volume) > 0;
    success &= preferences_.putBool("mute", pendingSettings_.muted) > 0;
    success &= preferences_.putBool("alarmOn", pendingSettings_.alarmEnabled) > 0;
    success &= preferences_.putUChar("alarmHour", pendingSettings_.alarmHour) > 0;
    success &= preferences_.putUChar("alarmMin", pendingSettings_.alarmMinute) > 0;
    success &= preferences_.putUShort("alarmFreq", pendingSettings_.alarmFrequency) > 0;

    for (uint8_t slot = 0; slot < Config::MAX_FAVORITES; ++slot) {
        char key[8] = {};
        std::snprintf(key, sizeof(key), "fav%u", static_cast<unsigned>(slot));
        const uint16_t value = slot < pendingSettings_.favoriteCount
            ? pendingSettings_.favorites[slot]
            : 0;
        success &= preferences_.putUShort(key, value) > 0;
    }

    dirty_ = !success;
    if (!success) {
        lastChangeAt_ = millis();
    }
    return success;
}
