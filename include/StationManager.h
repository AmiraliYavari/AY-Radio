#pragma once

#include <Arduino.h>
#include "Rds.h"

struct StationInfo {
    uint16_t frequency = 0;
    uint16_t programId = 0;
    uint8_t rssi = 0;
    uint8_t programType = 0;
    bool hasRds = false;
    char name[9] = {};
    char radioText[65] = {};
};

class StationManager {
public:
    static constexpr uint8_t MAX_STATIONS = 24;

    void clear();
    void addOrUpdate(
        uint16_t frequency,
        uint8_t rssi,
        uint16_t programId = 0,
        uint8_t programType = 0
    );
    void updateRds(uint16_t frequency, const RdsData& rds);
    void sortBySignal();

    uint8_t count() const { return count_; }
    const StationInfo* at(uint8_t index) const;
    const StationInfo* findByFrequency(uint16_t frequency) const;

    void moveSelection(int8_t direction);
    uint8_t selectedIndex() const { return selectedIndex_; }
    void select(uint8_t index);

private:
    StationInfo stations_[MAX_STATIONS];
    uint8_t count_ = 0;
    uint8_t selectedIndex_ = 0;
};
