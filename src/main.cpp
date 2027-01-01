#include <Arduino.h>
#include <cstdio>

#include "Audio.h"
#include "Config.h"
#include "Controls.h"
#include "Display.h"
#include "I2CBus.h"
#include "Radio.h"
#include "Storage.h"

namespace {
I2CBus i2c;
Radio radio;
Audio audio;
Controls controls;
Display display;
Storage storage;

RadioSettings settings;
RadioStatus radioStatus;

bool oledReady = false;
bool radioReady = false;
bool volumeMode = false;
bool autoScanActive = false;
bool favoriteCursorValid = false;
uint8_t favoriteCursor = 0;

uint32_t lastHeartbeatAt = 0;
uint32_t lastDisplayAt = 0;
uint32_t lastStatusAt = 0;
uint32_t messageUntil = 0;
const char* statusMessage = nullptr;

void showMessage(const char* message, uint32_t durationMs = 2200) {
    statusMessage = message;
    messageUntil = millis() + durationMs;
}

bool messageIsVisible(uint32_t now) {
    return statusMessage != nullptr &&
           static_cast<int32_t>(messageUntil - now) > 0;
}

void scheduleSettingsSave() {
    storage.scheduleSave(settings, millis());
}

void printI2CScan(bool& oledSeen, bool& radioSeen) {
    uint8_t found = 0;
    Serial.println("[I2C] scanning addresses 0x08..0x77");

    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        const uint8_t result = i2c.probe(address);
        if (result == 0) {
            ++found;
            Serial.printf("[I2C] device at 0x%02X\n", address);
            if (address == Config::ADDR_OLED) {
                oledSeen = true;
            }
            if (address == Config::ADDR_RDA_SEQUENTIAL ||
                address == Config::ADDR_RDA_RANDOM) {
                radioSeen = true;
            }
        } else if (result == 5) {
            Serial.println("[I2C] timeout; scan stopped");
            break;
        }
    }

    Serial.printf("[I2C] %u device address(es) acknowledged\n", found);
}

bool addFavorite(uint16_t frequency, bool replaceOldest) {
    for (uint8_t i = 0; i < settings.favoriteCount; ++i) {
        if (settings.favorites[i] == frequency) {
            return false;
        }
    }

    if (settings.favoriteCount < Config::MAX_FAVORITES) {
        settings.favorites[settings.favoriteCount++] = frequency;
        return true;
    }

    if (!replaceOldest) {
        return false;
    }

    for (uint8_t i = 1; i < Config::MAX_FAVORITES; ++i) {
        settings.favorites[i - 1] = settings.favorites[i];
    }
    settings.favorites[Config::MAX_FAVORITES - 1] = frequency;
    return true;
}

void updateSavedFrequency() {
    settings.frequency = radio.frequency();
    scheduleSettingsSave();
}

void startAutoScan() {
    if (autoScanActive) {
        radio.stopSeek();
        autoScanActive = false;
        updateSavedFrequency();
        showMessage("AUTO SCAN STOPPED");
        return;
    }

    if (!radio.setFrequency(Config::FM_MIN_FREQUENCY)) {
        showMessage("TUNE FAILED");
        return;
    }

    if (!radio.startSeek(true, true)) {
        showMessage("SCAN COULD NOT START");
        return;
    }

    settings.favoriteCount = 0;
    for (uint8_t i = 0; i < Config::MAX_FAVORITES; ++i) {
        settings.favorites[i] = 0;
    }

    autoScanActive = true;
    favoriteCursorValid = false;
    showMessage("SCANNING FM BAND", 4000);
}

void handleSeekResult() {
    const SeekResult result = radio.pollSeek();
    if (result == SeekResult::Idle || result == SeekResult::Pending) {
        return;
    }

    if (result == SeekResult::Error || result == SeekResult::Timeout) {
        const bool wasAutoScan = autoScanActive;
        autoScanActive = false;
        radio.stopSeek();
        if (wasAutoScan) {
            updateSavedFrequency();
        }
        showMessage(result == SeekResult::Timeout
            ? "SEEK TIMEOUT"
            : "SEEK I2C ERROR");
        return;
    }

    if (autoScanActive) {
        if (result == SeekResult::Found) {
            RadioStatus foundStatus;
            if (radio.readStatus(foundStatus) &&
                foundStatus.stationValid &&
                foundStatus.rssi >= Config::AUTO_SCAN_MIN_RSSI) {
                if (addFavorite(radio.frequency(), false)) {
                    Serial.printf(
                        "[SCAN] saved %u.%02u MHz (RSSI %u)\n",
                        static_cast<unsigned>(radio.frequency() / 100),
                        static_cast<unsigned>(radio.frequency() % 100),
                        static_cast<unsigned>(foundStatus.rssi)
                    );
                }
            }

            if (!radio.startSeek(true, true)) {
                autoScanActive = false;
                updateSavedFrequency();
                showMessage("SCAN RESTART FAILED");
            }
            return;
        }

        autoScanActive = false;
        favoriteCursor = 0;
        favoriteCursorValid = settings.favoriteCount > 0;
        updateSavedFrequency();
        showMessage(settings.favoriteCount > 0
            ? "AUTO SCAN COMPLETE"
            : "NO STATIONS FOUND");
        Serial.printf("[SCAN] complete: %u station(s)\n",
            static_cast<unsigned>(settings.favoriteCount));
        return;
    }

    if (result == SeekResult::Found) {
        updateSavedFrequency();
        showMessage("STATION FOUND");
    } else {
        showMessage("BAND LIMIT");
    }
}

void saveCurrentFavorite() {
    if (addFavorite(radio.frequency(), true)) {
        favoriteCursor = static_cast<uint8_t>(settings.favoriteCount - 1);
        favoriteCursorValid = true;
        scheduleSettingsSave();
        showMessage("FAVORITE SAVED");
    } else {
        showMessage("ALREADY IN FAVORITES");
    }
}

void selectNextFavorite() {
    if (settings.favoriteCount == 0) {
        showMessage("NO FAVORITES");
        return;
    }

    if (!favoriteCursorValid) {
        favoriteCursor = 0;
        favoriteCursorValid = true;
    } else {
        favoriteCursor = static_cast<uint8_t>(
            (favoriteCursor + 1) % settings.favoriteCount
        );
    }

    if (radio.setFrequency(settings.favorites[favoriteCursor])) {
        updateSavedFrequency();
        showMessage("FAVORITE LOADED");
    } else {
        showMessage("FAVORITE TUNE FAILED");
    }
}

void handleControlEvent(ControlEvent event) {
    switch (event) {
        case ControlEvent::RotateClockwise:
        case ControlEvent::RotateCounterClockwise: {
            if (radio.isSeeking()) {
                break;
            }

            const bool upward = event == ControlEvent::RotateClockwise;
            if (volumeMode) {
                if (upward) {
                    audio.volumeUp();
                } else {
                    audio.volumeDown();
                }
                settings.volume = audio.volume();
                scheduleSettingsSave();
            } else if (radio.stepFrequency(upward)) {
                updateSavedFrequency();
            } else {
                showMessage("TUNE FAILED");
            }
            break;
        }

        case ControlEvent::EncoderShort:
        case ControlEvent::MenuShort:
            volumeMode = !volumeMode;
            showMessage(volumeMode ? "VOLUME CONTROL" : "FREQUENCY CONTROL");
            break;

        case ControlEvent::EncoderLong:
        case ControlEvent::MenuLong:
            audio.toggleMute();
            settings.muted = audio.muted();
            scheduleSettingsSave();
            showMessage(audio.muted() ? "MUTED" : "AUDIO ON");
            break;

        case ControlEvent::FavoriteShort:
            if (!radio.isSeeking()) {
                selectNextFavorite();
            }
            break;

        case ControlEvent::FavoriteLong:
            if (!radio.isSeeking()) {
                saveCurrentFavorite();
            }
            break;

        case ControlEvent::ScanShort:
            if (autoScanActive) {
                startAutoScan();
            } else if (radio.isSeeking()) {
                radio.stopSeek();
                showMessage("SEEK STOPPED");
            } else if (radio.startSeek(true, false)) {
                showMessage("SEEKING UP");
            } else {
                showMessage("SEEK COULD NOT START");
            }
            break;

        case ControlEvent::ScanLong:
            startAutoScan();
            break;

        case ControlEvent::None:
        default:
            break;
    }
}

void renderDisplay(uint32_t now) {
    if (!oledReady || now - lastDisplayAt < Config::DISPLAY_REFRESH_MS) {
        return;
    }
    lastDisplayAt = now;

    DisplayState state;
    state.frequency = radioReady ? radio.frequency() : 0;
    state.volume = audio.volume();
    state.rssi = radioStatus.rssi;
    state.radioReady = radioReady;
    state.stereo = radioStatus.stereo;
    state.muted = audio.muted();
    state.volumeMode = volumeMode;
    state.seeking = radio.isSeeking();
    state.autoScan = autoScanActive;
    state.message = messageIsVisible(now) ? statusMessage : nullptr;

    display.render(state);
}
} // namespace

void setup() {
    Serial.begin(Config::SERIAL_BAUD);
    pinMode(Config::PIN_STATUS_LED, OUTPUT);
    digitalWrite(Config::PIN_STATUS_LED, LOW);
    delay(100);

    Serial.println();
    Serial.println("================================");
    Serial.println("          AY RADIO");
    Serial.println("================================");

    if (!i2c.begin()) {
        Serial.println("[STAGE 1] FAIL: I2C bus did not release SDA/SCL.");
        showMessage("I2C BUS ERROR");
        return;
    }

    bool oledSeen = false;
    bool radioSeen = false;
    printI2CScan(oledSeen, radioSeen);

    if (oledSeen && radioSeen) {
        Serial.println("[STAGE 1] PASS: ESP32 and I2C devices detected.");
    } else {
        Serial.println("[STAGE 1] PARTIAL: check OLED/RDA5807M wiring.");
    }

    if (oledSeen) {
        oledReady = display.begin();
        Serial.println(oledReady
            ? "[STAGE 3] PASS: SSD1306 initialized."
            : "[STAGE 3] FAIL: SSD1306 initialization failed.");
    }

    controls.begin();
    Serial.println("[STAGE 4] PASS: encoder and button inputs initialized.");

    if (!storage.begin()) {
        Serial.println("[STAGE 5] WARNING: NVS storage unavailable; defaults will be used.");
    } else {
        settings = storage.load();
        Serial.println("[STAGE 5] PASS: settings loaded from NVS.");
    }

    if (radioSeen) {
        radioReady = radio.begin(settings.frequency);
    }

    if (radioReady) {
        audio.begin(&radio, settings.volume, settings.muted);
        Serial.println("[STAGE 2] PASS: RDA5807M powered and tuned.");
        Serial.println("[STAGE 5] PASS: volume/mute policy connected.");
        Serial.println("Controls: encoder=freq/volume, hold=mute, FAV=next/save, SCAN=seek/auto-scan.");
        showMessage("AY RADIO READY");
    } else {
        Serial.println("[STAGE 2] FAIL: RDA5807M not detected or failed to tune.");
        showMessage("CHECK RADIO MODULE");
    }

    radioStatus.frequency = radio.frequency();
}

void loop() {
    const uint32_t now = millis();

    if (now - lastHeartbeatAt >= Config::HEARTBEAT_MS) {
        lastHeartbeatAt = now;
        digitalWrite(
            Config::PIN_STATUS_LED,
            !digitalRead(Config::PIN_STATUS_LED)
        );
    }

    if (radioReady) {
        handleControlEvent(controls.poll());

        if (radio.isSeeking()) {
            handleSeekResult();
        }

        if (now - lastStatusAt >= Config::STATUS_REFRESH_MS) {
            lastStatusAt = now;
            RadioStatus nextStatus;
            if (radio.readStatus(nextStatus)) {
                radioStatus = nextStatus;
            }
        }

        storage.update(now);
    }

    renderDisplay(now);
}
