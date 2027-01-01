# AY Radio — Architecture

## Firmware modules

| Module | Responsibility |
|---|---|
| Config | GPIO mapping, band limits, timing and feature limits |
| I2CBus | Wire initialization, stuck-bus recovery and address probing |
| Radio | RDA5807M register access, tuning, seeking and signal status |
| Display | SSD1306 rendering through U8g2 |
| Controls | Rotary quadrature decoding, debounce and short/long button events |
| Audio | Volume ceiling and mute policy through IVolumeOutput |
| Storage | Preferences/NVS settings and delayed persistence |
| main.cpp | Boot sequence, application state and module integration |

## Data flow

~~~mermaid
flowchart TD
    Controls -->|events| Main[main.cpp]
    Main -->|state| Display
    Main -->|frequency / seek| Radio
    Main -->|volume / mute| Audio
    Audio -->|IVolumeOutput| Radio
    Main -->|settings snapshot| Storage
    Radio -->|I2C| I2CBus
    Display -->|I2C| I2CBus
~~~

Controls do not call the tuner or display directly. They emit events; main.cpp owns application state and coordinates the modules. Display receives a read-only view-state structure.

## RDA5807M register access

The implementation uses direct register access at 7-bit I2C address 0x11. The sequential access address 0x10 is retained for bus diagnostics and future burst reads.

The current implementation uses:
- 0x02: power, mute, mono and seek configuration.
- 0x03: channel, tune, band and spacing.
- 0x05: seek threshold, LNA selection and 4-bit tuner volume.
- 0x0A: tune/seek completion, band-limit flag, stereo state and channel.
- 0x0B: RSSI and FM station-valid status.

The user-visible frequency uses 10 kHz units (9950 means 99.50 MHz). The receiver's 87–108 MHz band is mapped from its 87.0 MHz register base in 100 kHz channel increments. The user interface restricts manual tuning to 87.5–108.0 MHz.

Seek is polled asynchronously from loop(); it does not wait in a long blocking loop. Manual Seek wraps at the band boundary. Auto Scan stops at the upper band boundary and retains up to eight accepted stations.

## Audio policy

Audio implements a software volume ceiling and mute state. Radio implements IVolumeOutput and translates those operations into RDA5807M register writes. The tuner provides 16 hardware volume steps; the application limits the UI to Config::MAX_VOLUME.

For a single-speaker build, RADIO_FORCE_MONO is enabled. The RDA5807M LOUT signal feeds one PAM8403 input channel. PAM8403 speaker outputs are bridge-tied and must not be grounded.

## Persistence

Preferences stores:
- Last tuned frequency
- Volume and mute state
- Up to eight favorite frequencies

Changes are snapshotted and written after a quiet interval (STORAGE_SAVE_DELAY_MS) to reduce flash writes while the user is turning the encoder. Persistence is disabled gracefully if Preferences cannot be initialized.

## Folder layout

~~~text
include/   Module interfaces and shared configuration
src/       Firmware implementations
docs/      Architecture, hardware notes and test checklist
~~~

## Dependencies

| Purpose | Dependency |
|---|---|
| ESP32 runtime | PlatformIO espressif32, Arduino framework |
| OLED | olikraus/U8g2 |
| Settings | ESP32 Arduino Preferences |
| I2C | ESP32 Arduino Wire |
| Controls | Arduino GPIO and millis(); no extra library |
