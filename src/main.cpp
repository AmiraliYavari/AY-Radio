#include <Arduino.h>
#include <cstdio>

#include "Audio.h"
#include "AudioRouter.h"
#include "BluetoothAudio.h"
#include "Clock.h"
#include "Config.h"
#include "Controls.h"
#include "Display.h"
#include "I2CBus.h"
#include "RadioNetwork.h"
#include "Radio.h"
#include "StationManager.h"
#include "Storage.h"

namespace {
I2CBus i2c;
Radio radio;
Audio audio;
AudioRouter audioRouter;
BluetoothAudio bluetooth;
Clock clockManager;
Controls controls;
Display display;
Network network;
Storage storage;
StationManager stationManager;

RadioSettings settings;
RadioStatus radioStatus;

bool oledReady = false;
bool radioReady = false;
bool volumeMode = false;
bool autoScanActive = false;
bool autoScanDwell = false;
DisplayPage displayPage = DisplayPage::Home;

uint32_t lastHeartbeatAt = 0;
uint32_t lastDisplayAt = 0;
uint32_t lastStatusAt = 0;
uint32_t lastRdsAt = 0;
uint32_t scanNextAt = 0;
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
            if (address == Config::ADDR_OLED) oledSeen = true;
            if (address == Config::ADDR_RDA_SEQUENTIAL ||
                address == Config::ADDR_RDA_RANDOM) radioSeen = true;
        } else if (result == 5) {
            Serial.println("[I2C] timeout; scan stopped");
            break;
        }
    }

    Serial.printf("[I2C] %u device address(es) acknowledged\n", found);
}

bool addFavorite(uint16_t frequency, bool replaceOldest) {
    for (uint8_t i = 0; i < settings.favoriteCount; ++i) {
        if (settings.favorites[i] == frequency) return false;
    }

    if (settings.favoriteCount < Config::MAX_FAVORITES) {
        settings.favorites[settings.favoriteCount++] = frequency;
        return true;
    }

    if (!replaceOldest) return false;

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
        autoScanDwell = false;
        updateSavedFrequency();
        stationManager.sortBySignal();
        showMessage("AUTO SCAN STOPPED");
        return;
    }

    if (!radio.setFrequency(Config::FM_MIN_FREQUENCY)) {
        showMessage("TUNE FAILED");
        return;
    }

    stationManager.clear();

    if (!radio.startSeek(true, true)) {
        showMessage("SCAN COULD NOT START");
        return;
    }

    autoScanActive = true;
    autoScanDwell = false;
    displayPage = DisplayPage::Stations;
    showMessage("SCANNING FM BAND", 4000);
}

void handleSeekResult() {
    const SeekResult result = radio.pollSeek();
    if (result == SeekResult::Idle || result == SeekResult::Pending) return;

    if (result == SeekResult::Error || result == SeekResult::Timeout) {
        const bool wasAutoScan = autoScanActive;
        autoScanActive = false;
        autoScanDwell = false;
        radio.stopSeek();
        if (wasAutoScan) updateSavedFrequency();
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
                stationManager.addOrUpdate(
                    radio.frequency(),
                    foundStatus.rssi,
                    radio.rdsData().programId,
                    radio.rdsData().programType
                );
            }
            // Leave time for RDS groups to arrive before the next seek.
            autoScanDwell = true;
            scanNextAt = millis() + Config::SCAN_RDS_DWELL_MS;
            return;
        }

        autoScanActive = false;
        autoScanDwell = false;
        stationManager.sortBySignal();
        updateSavedFrequency();
        showMessage(stationManager.count() > 0
            ? "AUTO SCAN COMPLETE"
            : "NO STATIONS FOUND");
        Serial.printf("[SCAN] complete: %u station(s)\n",
            static_cast<unsigned>(stationManager.count()));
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

    static uint8_t favoriteCursor = 0;
    favoriteCursor = static_cast<uint8_t>(
        (favoriteCursor + 1) % settings.favoriteCount
    );

    if (radio.setFrequency(settings.favorites[favoriteCursor])) {
        updateSavedFrequency();
        showMessage("FAVORITE LOADED");
    } else {
        showMessage("FAVORITE TUNE FAILED");
    }
}

void activateSelectedStation() {
    const StationInfo* station = stationManager.at(
        stationManager.selectedIndex()
    );
    if (station == nullptr) {
        showMessage("NO SCAN RESULTS");
        return;
    }

    if (radio.setFrequency(station->frequency)) {
        updateSavedFrequency();
        displayPage = DisplayPage::Home;
        showMessage("STATION SELECTED");
    } else {
        showMessage("TUNE FAILED");
    }
}

void handleControlEvent(ControlEvent event) {
    switch (event) {
        case ControlEvent::RotateClockwise:
        case ControlEvent::RotateCounterClockwise: {
            const bool upward = event == ControlEvent::RotateClockwise;
            if (radio.isSeeking()) break;

            if (displayPage == DisplayPage::Stations && !volumeMode) {
                stationManager.moveSelection(upward ? 1 : -1);
            } else if (displayPage == DisplayPage::Home && volumeMode) {
                if (upward) audio.volumeUp();
                else audio.volumeDown();
                settings.volume = audio.volume();
                bluetooth.setVolume(static_cast<uint8_t>(
                    (static_cast<uint16_t>(audio.volume()) * 127U) /
                    Config::MAX_VOLUME
                ));
                scheduleSettingsSave();
            } else if (displayPage == DisplayPage::Home) {
                if (radio.stepFrequency(upward)) updateSavedFrequency();
                else showMessage("TUNE FAILED");
            }
            break;
        }

        case ControlEvent::EncoderShort:
            if (displayPage == DisplayPage::Stations) {
                activateSelectedStation();
            } else {
                volumeMode = !volumeMode;
                showMessage(volumeMode ? "VOLUME CONTROL" : "FREQUENCY CONTROL");
            }
            break;

        case ControlEvent::MenuShort:
            displayPage = static_cast<DisplayPage>(
                (static_cast<uint8_t>(displayPage) + 1U) % 4U
            );
            volumeMode = false;
            break;

        case ControlEvent::EncoderLong:
        case ControlEvent::MenuLong:
            audio.toggleMute();
            settings.muted = audio.muted();
            scheduleSettingsSave();
            showMessage(audio.muted() ? "MUTED" : "AUDIO ON");
            break;

        case ControlEvent::FavoriteShort:
            if (displayPage == DisplayPage::System) {
                const AudioSource requested = audioRouter.source() == AudioSource::FM
                    ? AudioSource::Bluetooth
                    : AudioSource::FM;
                if (audioRouter.select(requested, bluetooth.connected())) {
                    showMessage(requested == AudioSource::Bluetooth
                        ? "BLUETOOTH SOURCE"
                        : "FM SOURCE");
                } else {
                    showMessage("BLUETOOTH NOT CONNECTED");
                }
            } else if (!radio.isSeeking()) {
                selectNextFavorite();
            }
            break;

        case ControlEvent::FavoriteLong:
            if (!radio.isSeeking()) saveCurrentFavorite();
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
    if (!oledReady || now - lastDisplayAt < Config::DISPLAY_REFRESH_MS) return;
    lastDisplayAt = now;

    char timeText[8] = {};
    if (!clockManager.format(timeText, sizeof(timeText))) {
        std::snprintf(timeText, sizeof(timeText), "--:--");
    }

    DisplayState state;
    state.page = displayPage;
    state.frequency = radioReady ? radio.frequency() : 0;
    state.volume = audio.volume();
    state.rssi = radioStatus.rssi;
    state.radioReady = radioReady;
    state.stereo = radioStatus.stereo;
    state.muted = audio.muted();
    state.volumeMode = volumeMode;
    state.seeking = radio.isSeeking();
    state.autoScan = autoScanActive;
    state.wifiConnected = network.connected();
    state.bluetoothEnabled = bluetooth.enabled();
    state.bluetoothConnected = bluetooth.connected();
    state.audioSource = audioRouter.source();
    state.alarmEnabled = settings.alarmEnabled;
    state.alarmHour = settings.alarmHour;
    state.alarmMinute = settings.alarmMinute;
    state.sleepRemainingSeconds = clockManager.sleepRemainingSeconds();
    state.timeText = timeText;
    state.message = messageIsVisible(now) ? statusMessage : nullptr;
    state.rds = &radio.rdsData();
    state.stations = &stationManager;

    display.render(state);
}

void syncBluetoothVolume() {
    static int16_t lastAppliedVolume = -1;
    const uint8_t bluetoothVolume = audio.muted()
        ? 0
        : static_cast<uint8_t>(
            (static_cast<uint16_t>(audio.volume()) * 127U) /
            Config::MAX_VOLUME
        );

    if (bluetoothVolume != lastAppliedVolume) {
        bluetooth.setVolume(bluetoothVolume);
        lastAppliedVolume = bluetoothVolume;
    }
}

void updateBluetoothRouting() {
#if AY_ENABLE_BLUETOOTH
    if (!bluetooth.connected() &&
        audioRouter.source() == AudioSource::Bluetooth) {
        audioRouter.select(AudioSource::FM, false);
        showMessage("BLUETOOTH DISCONNECTED");
    }
#endif
}
} // namespace

void setup() {
    Serial.begin(Config::SERIAL_BAUD);
    pinMode(Config::PIN_STATUS_LED, OUTPUT);
    digitalWrite(Config::PIN_STATUS_LED, LOW);
    delay(100);

    Serial.println();
    Serial.println("================================");
    Serial.println("       AY RADIO GEN 2");
    Serial.println("================================");

    if (!i2c.begin()) {
        Serial.println("[STAGE 1] FAIL: I2C bus did not release SDA/SCL.");
        showMessage("I2C BUS ERROR");
        return;
    }

    bool oledSeen = false;
    bool radioSeen = false;
    printI2CScan(oledSeen, radioSeen);
    Serial.println(oledSeen && radioSeen
        ? "[STAGE 1] PASS: ESP32 and I2C devices detected."
        : "[STAGE 1] PARTIAL: check OLED/RDA5807M wiring.");

    if (oledSeen) {
        oledReady = display.begin();
        Serial.println(oledReady
            ? "[STAGE 3] PASS: SSD1306 initialized."
            : "[STAGE 3] FAIL: SSD1306 initialization failed.");
    }

    controls.begin();
    audioRouter.begin();

    if (!storage.begin()) {
        Serial.println("[STORAGE] NVS unavailable; defaults will be used.");
    } else {
        settings = storage.load();
        Serial.println("[STORAGE] Settings loaded.");
    }

    clockManager.setAlarm(
        settings.alarmEnabled,
        settings.alarmHour,
        settings.alarmMinute,
        settings.alarmFrequency
    );

    if (radioSeen) {
        radioReady = radio.begin(settings.frequency);
    }

    if (radioReady) {
        audio.begin(&radio, settings.volume, settings.muted);
        Serial.println("[STAGE 2] PASS: RDA5807M powered and tuned.");
        Serial.println("[STAGE 5] PASS: volume/mute policy connected.");
    } else {
        Serial.println("[STAGE 2] FAIL: RDA5807M not detected or failed to tune.");
    }

#if AY_ENABLE_BLUETOOTH
    if (bluetooth.begin()) {
        bluetooth.setVolume(static_cast<uint8_t>(
            (static_cast<uint16_t>(audio.volume()) * 127U) / Config::MAX_VOLUME
        ));
        Serial.println("[BLUETOOTH] A2DP sink started.");
    } else {
        Serial.println("[BLUETOOTH] Failed to initialize I2S/A2DP.");
    }
#else
    Serial.println("[BLUETOOTH] Disabled in this build. Add PCM5102 + analog switch before enabling.");
#endif

    network.begin(
        radio,
        audio,
        audioRouter,
        bluetooth,
        clockManager,
        stationManager,
        storage,
        settings
    );

    Serial.println("[STAGE 4] PASS: controls initialized.");
    Serial.println("[GEN 2] RDS, Station Manager, pages, Wi-Fi API and OTA are ready where configured.");
    showMessage(radioReady ? "AY RADIO GEN 2" : "CHECK RADIO MODULE");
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

    network.update();
    if (network.consumeAutoScanRequest()) {
        startAutoScan();
    }

    bluetooth.update();
    syncBluetoothVolume();
    updateBluetoothRouting();

    clockManager.update();
    if (clockManager.consumeAlarmTrigger() && radioReady) {
        radio.setFrequency(settings.alarmFrequency);
        audioRouter.select(AudioSource::FM, false);
        audio.setMuted(false);
        settings.frequency = radio.frequency();
        settings.muted = false;
        scheduleSettingsSave();
        showMessage("ALARM");
    }
    if (clockManager.consumeSleepTrigger()) {
        audio.setMuted(true);
        settings.muted = true;
        scheduleSettingsSave();
        showMessage("SLEEP TIMER");
    }

    if (radioReady) {
        handleControlEvent(controls.poll());

        if (radio.isSeeking()) {
            handleSeekResult();
        }

        if (autoScanActive && autoScanDwell &&
            static_cast<int32_t>(now - scanNextAt) >= 0) {
            autoScanDwell = false;
            if (!radio.startSeek(true, true)) {
                autoScanActive = false;
                updateSavedFrequency();
                showMessage("SCAN RESTART FAILED");
            }
        }

        if (!radio.isSeeking() &&
            now - lastRdsAt >= Config::RDS_POLL_INTERVAL_MS) {
            lastRdsAt = now;
            if (radio.pollRds()) {
                stationManager.updateRds(radio.frequency(), radio.rdsData());
            }
        }

        if (now - lastStatusAt >= Config::STATUS_REFRESH_MS) {
            lastStatusAt = now;
            RadioStatus nextStatus;
            if (radio.readStatus(nextStatus)) {
                radioStatus = nextStatus;
            }
        }

    }

    storage.update(now);
    renderDisplay(now);
}
