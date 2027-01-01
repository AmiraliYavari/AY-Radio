#include "Clock.h"

#include <cstdio>
#include <cstring>

void Clock::begin(const char* timezone) {
    if (timezone != nullptr && timezone[0] != '\0') {
        setenv("TZ", timezone, 1);
        tzset();
    }
    configTime(0, 0, "pool.ntp.org", "time.cloudflare.com", "time.google.com");
}

bool Clock::localTime(struct tm& value) const {
    if (!timeValid_) {
        return false;
    }
    const time_t now = time(nullptr);
    return localtime_r(&now, &value) != nullptr;
}

void Clock::update() {
    const time_t now = time(nullptr);
    timeValid_ = now > 1704067200; // 2024-01-01; ignore an unset RTC epoch.

    if (timeValid_ && alarmEnabled_) {
        struct tm local {};
        if (localtime_r(&now, &local) != nullptr &&
            local.tm_hour == alarmHour_ &&
            local.tm_min == alarmMinute_ &&
            local.tm_yday != lastAlarmYearDay_) {
            lastAlarmYearDay_ = local.tm_yday;
            alarmTriggered_ = true;
        }
    }

    if (sleepActive_ &&
        static_cast<int32_t>(millis() - sleepDeadline_) >= 0) {
        sleepActive_ = false;
        sleepTriggered_ = true;
    }
}

bool Clock::format(char* target, size_t capacity) const {
    if (target == nullptr || capacity < 6 || !timeValid_) {
        return false;
    }

    struct tm local {};
    if (!localTime(local)) {
        return false;
    }

    return std::strftime(target, capacity, "%H:%M", &local) > 0;
}

void Clock::setAlarm(
    bool enabled,
    uint8_t hour,
    uint8_t minute,
    uint16_t frequency
) {
    if (hour > 23 || minute > 59) {
        return;
    }
    alarmEnabled_ = enabled;
    alarmHour_ = hour;
    alarmMinute_ = minute;
    if (frequency >= 8750 && frequency <= 10800 &&
        (frequency - 8700) % 10 == 0) {
        alarmFrequency_ = frequency;
    }
    alarmTriggered_ = false;
}

bool Clock::consumeAlarmTrigger() {
    const bool result = alarmTriggered_;
    alarmTriggered_ = false;
    return result;
}

void Clock::setSleepTimer(uint16_t minutes) {
    if (minutes == 0) {
        cancelSleepTimer();
        return;
    }
    sleepDeadline_ = millis() + static_cast<uint32_t>(minutes) * 60000UL;
    sleepActive_ = true;
    sleepTriggered_ = false;
}

void Clock::cancelSleepTimer() {
    sleepActive_ = false;
    sleepTriggered_ = false;
}

bool Clock::consumeSleepTrigger() {
    const bool result = sleepTriggered_;
    sleepTriggered_ = false;
    return result;
}

uint32_t Clock::sleepRemainingSeconds() const {
    if (!sleepActive_) {
        return 0;
    }
    const int32_t remaining = static_cast<int32_t>(sleepDeadline_ - millis());
    return remaining > 0 ? static_cast<uint32_t>(remaining) / 1000UL : 0;
}
