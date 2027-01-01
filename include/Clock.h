#pragma once

#include <Arduino.h>
#include <time.h>

class Clock {
public:
    void begin(const char* timezone);
    void update();

    bool isTimeValid() const { return timeValid_; }
    bool format(char* target, size_t capacity) const;
    bool localTime(struct tm& value) const;

    void setAlarm(bool enabled, uint8_t hour, uint8_t minute, uint16_t frequency);
    bool alarmEnabled() const { return alarmEnabled_; }
    bool consumeAlarmTrigger();
    uint8_t alarmHour() const { return alarmHour_; }
    uint8_t alarmMinute() const { return alarmMinute_; }
    uint16_t alarmFrequency() const { return alarmFrequency_; }

    void setSleepTimer(uint16_t minutes);
    void cancelSleepTimer();
    bool consumeSleepTrigger();
    uint32_t sleepRemainingSeconds() const;

private:
    bool timeValid_ = false;
    bool alarmEnabled_ = false;
    bool alarmTriggered_ = false;
    bool sleepTriggered_ = false;
    bool sleepActive_ = false;

    uint8_t alarmHour_ = 7;
    uint8_t alarmMinute_ = 0;
    uint16_t alarmFrequency_ = 9950;

    int lastAlarmYearDay_ = -1;
    uint32_t sleepDeadline_ = 0;
};
