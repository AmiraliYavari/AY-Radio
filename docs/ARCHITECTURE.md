# AY Radio Generation 2 — Architecture

## System overview

~~~mermaid
flowchart TD
    Controls --> Main[Application State]
    Network[Wi-Fi REST API / OTA] --> Main
    Main --> Display[SSD1306 UI]
    Main --> Radio[RDA5807M]
    Main --> Stations[Station Manager]
    Main --> Clock[NTP Clock / Alarm / Sleep]
    Main --> Storage[Preferences / NVS]
    Main --> Audio[Audio Policy]
    Audio --> Radio
    Audio --> BT[Bluetooth A2DP]
    Radio --> RDS[RDS Decoder]
    RDS --> Stations
    BT --> I2S[ESP32 I2S]
    I2S --> DAC[External I2S DAC]
    Radio --> Mux[Audio Source Mux]
    DAC --> Mux
    Mux --> Amplifier[PAM8403 / Speaker]
~~~

## Modules

| Module | Responsibility |
|---|---|
| Config | GPIO, FM band, timers, feature flags |
| I2CBus | Wire initialization, bus recovery and probing |
| Radio | RDA5807M tune, seek, status and RDS register access |
| RdsDecoder | PS, RadioText, PI and PTY parsing |
| StationManager | Deduplicated scan results, RSSI sorting and selection |
| Display | SSD1306 pages: Home, Stations, RDS, System |
| Controls | Encoder quadrature, debounce and button events |
| Audio | Volume ceiling and mute policy |
| AudioRouter | Selects FM or Bluetooth on an external analog mux |
| BluetoothAudio | Optional A2DP sink with I2S output |
| Clock | NTP time, timezone, daily alarm and sleep timer |
| Network | Wi-Fi, authenticated HTTP dashboard/API and OTA |
| Storage | Preferences/NVS for frequency, volume, mute, favorites and alarm |
| main.cpp | Application state, event routing and module coordination |

## RDA5807M / RDS

Direct register access uses 7-bit I2C address 0x11; sequential status access uses 0x10. The RDS implementation reads the 12-byte window from registers 0x0A–0x0F.

- 0x0A: RDS ready, seek/tune complete, seek failure and stereo.
- 0x0B: BLER A/B error levels, FM_TRUE and RSSI.
- 0x0C–0x0F: RDS blocks A, B, C and D.

The decoder handles Group 0A/0B Program Service names (8 characters), Group 2A RadioText (up to 64 characters), Group 2B RadioText (up to 32 characters), PI and PTY. Uncorrectable A/B blocks are rejected. Character conversion is currently ASCII-oriented. RDS availability depends on the station transmitting it and RF conditions.

## Station discovery

The RAM station directory holds up to 24 results. Stations are associated by frequency or PI, retain RSSI and RDS metadata, and can be sorted strongest-first. It is separate from the user's eight persistent favorites; Auto Scan must not erase Favorites.

The scan loop seeks a valid station, waits briefly for RDS groups, then continues. Dwell time and RSSI threshold need calibration against real stations and the actual antenna.

## Network and security

Wi-Fi uses Station mode. Credentials live in ignored local include/Secrets.h. The HTTP server exposes a Basic-Authenticated dashboard and REST API; OTA has a separate password.

HTTP is not TLS-encrypted. Use only a trusted LAN; do not expose port 80 to the public internet. Use HTTPS/VPN for remote access. API routes are registered once and retained across Wi-Fi reconnection.

## Clock and timers

NTP provides wall-clock time when network time is available. The POSIX timezone string in Secrets.h converts UTC to local time and handles DST when configured correctly.

- Daily alarm: once per local day at configured hour/minute.
- Sleep timer: monotonic millis() deadline that requests mute.
- No battery-backed RTC is implemented; time after power loss needs NTP synchronization.

## Bluetooth and audio routing

Bluetooth A2DP is compiled only when AY_ENABLE_BLUETOOTH=1. The default esp32dev environment disables it.

The optional esp32dev-bt environment expects:
- Original ESP32 (for example ESP32-WROOM-32).
- External I2S DAC such as PCM5102.
- Analog audio mux to select FM LOUT or Bluetooth DAC output.
- Mux select GPIO18; I2S BCLK=GPIO26, WS=GPIO25, DATA=GPIO19.

The sink downmixes stereo to mono for the current one-speaker route. The DAC, analog switching, coupling, grounding and amplifier wiring must be installed before enabling Bluetooth mode.

## Persistent settings

Preferences stores the last FM frequency, volume, mute state, up to eight favorite frequencies, and alarm enabled/hour/minute/frequency. The sleep timer is volatile. Writes are delayed to reduce flash wear.

## Dependencies

| Purpose | Dependency |
|---|---|
| ESP32 runtime | PlatformIO espressif32 9.x, Arduino framework |
| OLED | olikraus/U8g2 |
| Bluetooth optional | ESP32-A2DP |
| Network | ESP32 WiFi, WebServer, ArduinoOTA |
| Time | Arduino-ESP32 SNTP/time support |
| Storage | ESP32 Preferences |
| Controls | Internal GPIO/millis state machines |
