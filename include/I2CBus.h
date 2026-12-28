#pragma once
#include <Arduino.h>

// مدیریت باس I2C: راه‌اندازی، بازیابی باس قفل‌شده و بررسی حضور ماژول‌ها.
class I2CBus {
public:
    // false یعنی باس قفل است یا درایور I2C راه‌اندازی نشد.
    bool begin();

    // کد خطای Wire: صفر یعنی ماژول پاسخ داد.
    uint8_t probe(uint8_t address);

    bool isPresent(uint8_t address) { return probe(address) == 0; }

private:
    bool recover();
};
