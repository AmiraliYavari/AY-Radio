#pragma once

#include <Arduino.h>

class WebServer;
class Radio;
class Audio;
class AudioRouter;
class BluetoothAudio;
class Clock;
class StationManager;
class Storage;
struct RadioSettings;

class Network {
public:
    bool begin(
        Radio& radio,
        Audio& audio,
        AudioRouter& audioRouter,
        BluetoothAudio& bluetooth,
        Clock& clock,
        StationManager& stations,
        Storage& storage,
        RadioSettings& settings
    );
    void update();
    bool connected() const;
    bool consumeAutoScanRequest();

private:
    void registerRoutes();
    bool authorize();
    void sendStatus();
    void sendStations();
    bool startServices();

    WebServer* server_ = nullptr;
    Radio* radio_ = nullptr;
    Audio* audio_ = nullptr;
    AudioRouter* audioRouter_ = nullptr;
    BluetoothAudio* bluetooth_ = nullptr;
    Clock* clock_ = nullptr;
    StationManager* stations_ = nullptr;
    Storage* storage_ = nullptr;
    RadioSettings* settings_ = nullptr;

    uint32_t lastReconnectAt_ = 0;
    bool started_ = false;
    bool routesRegistered_ = false;
    bool autoScanRequested_ = false;
};
