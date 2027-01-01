#pragma once

#include <stdint.h>

#ifndef AY_ENABLE_BLUETOOTH
#define AY_ENABLE_BLUETOOTH 0
#endif

namespace Config {
constexpr uint32_t SERIAL_BAUD = 115200;

// Shared I2C bus: SSD1306 OLED + RDA5807M tuner.
constexpr int PIN_SDA = 21;
constexpr int PIN_SCL = 22;
constexpr uint32_t I2C_FREQUENCY_HZ = 100000;
constexpr uint16_t I2C_TIMEOUT_MS = 50;

constexpr uint8_t ADDR_OLED = 0x3C;
constexpr uint8_t ADDR_RDA_SEQUENTIAL = 0x10;
constexpr uint8_t ADDR_RDA_RANDOM = 0x11;

// FM values use 10 kHz units: 9950 means 99.50 MHz.
constexpr uint16_t FM_REGISTER_BASE = 8700;
constexpr uint16_t FM_MIN_FREQUENCY = 8750;
constexpr uint16_t FM_MAX_FREQUENCY = 10800;
constexpr uint16_t FM_STEP = 10;
constexpr uint16_t DEFAULT_FREQUENCY = 9950;

// KY-040 and front-panel buttons. Wire every switch between GPIO and GND.
constexpr int PIN_ENC_CLK = 32;
constexpr int PIN_ENC_DT = 33;
constexpr int PIN_ENC_SW = 27;
constexpr int PIN_BTN_MENU = 13;
constexpr int PIN_BTN_FAV = 14;
constexpr int PIN_BTN_SCAN = 4;
constexpr int PIN_STATUS_LED = 2;

// Optional Bluetooth A2DP hardware: PCM5102 DAC + analog source switch.
constexpr int PIN_AUDIO_MUX_SELECT = 18;
constexpr int PIN_BT_I2S_BCLK = 26;
constexpr int PIN_BT_I2S_WS = 25;
constexpr int PIN_BT_I2S_DATA = 19;
constexpr char BLUETOOTH_DEVICE_NAME[] = "AY Radio";

constexpr bool ENABLE_RDS = true;
constexpr bool RADIO_FORCE_MONO = true; // One-speaker wiring uses LOUT.
constexpr uint8_t DEFAULT_VOLUME = 8;
constexpr uint8_t MAX_VOLUME = 12;
constexpr uint8_t AUTO_SCAN_MIN_RSSI = 18;
constexpr uint8_t MAX_FAVORITES = 8;
constexpr uint8_t MAX_SCANNED_STATIONS = 24;

constexpr uint16_t RADIO_TUNE_TIMEOUT_MS = 1200;
constexpr uint16_t RADIO_SEEK_TIMEOUT_MS = 15000;
constexpr uint16_t BUTTON_DEBOUNCE_MS = 35;
constexpr uint16_t BUTTON_LONG_PRESS_MS = 650;
constexpr uint32_t STORAGE_SAVE_DELAY_MS = 1500;
constexpr uint32_t DISPLAY_REFRESH_MS = 250;
constexpr uint32_t STATUS_REFRESH_MS = 500;
constexpr uint32_t RDS_POLL_INTERVAL_MS = 80;
constexpr uint16_t SCAN_RDS_DWELL_MS = 1800;
constexpr uint32_t HEARTBEAT_MS = 500;

constexpr uint16_t WIFI_CONNECT_TIMEOUT_MS = 12000;
constexpr uint16_t HTTP_PORT = 80;
constexpr char OTA_HOSTNAME[] = "ay-radio";
} // namespace Config
