#pragma once
#include <stdint.h>

// تمام پایه‌ها و ثابت‌ها فقط اینجا تعریف می‌شوند.
namespace Config {

constexpr uint32_t SERIAL_BAUD = 115200;

// I2C (مشترک بین OLED و RDA5807M)
constexpr int PIN_SDA = 21;
constexpr int PIN_SCL = 22;
constexpr uint32_t I2C_FREQUENCY_HZ = 100000;  // بعد از اطمینان از سیم‌کشی: 400000
constexpr uint16_t I2C_TIMEOUT_MS = 50;

// آدرس‌ها (7 بیتی)
constexpr uint8_t ADDR_OLED = 0x3C;
constexpr uint8_t ADDR_RDA_SEQUENTIAL = 0x10;
constexpr uint8_t ADDR_RDA_RANDOM = 0x11;

// انکودر و کلیدها (مرحله ۴)
constexpr int PIN_ENC_CLK = 32;
constexpr int PIN_ENC_DT = 33;
constexpr int PIN_ENC_SW = 27;
constexpr int PIN_BTN_MENU = 13;
constexpr int PIN_BTN_FAV = 14;
constexpr int PIN_BTN_SCAN = 4;
// GPIO25 و GPIO26 برای خروجی صدای آینده (Bluetooth/DAC) خالی می‌مانند.

constexpr int PIN_STATUS_LED = 2;  // LED روی برد

constexpr uint32_t HEARTBEAT_MS = 500;
constexpr uint32_t RESCAN_PERIOD_MS = 5000;

}  // namespace Config
