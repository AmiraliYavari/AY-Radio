#include "StationManager.h"

#include <cstring>

void StationManager::clear() {
    std::memset(stations_, 0, sizeof(stations_));
    count_ = 0;
    selectedIndex_ = 0;
}

void StationManager::addOrUpdate(
    uint16_t frequency,
    uint8_t rssi,
    uint16_t programId,
    uint8_t programType
) {
    if (frequency == 0) {
        return;
    }

    StationInfo* target = nullptr;

    for (uint8_t i = 0; i < count_; ++i) {
        const bool sameFrequency = stations_[i].frequency == frequency;
        const bool sameProgram = programId != 0 &&
            stations_[i].programId == programId;

        if (sameFrequency || sameProgram) {
            target = &stations_[i];
            break;
        }
    }

    if (target == nullptr) {
        if (count_ < MAX_STATIONS) {
            target = &stations_[count_++];
        } else {
            // Keep the strongest stations when the scan table is full.
            sortBySignal();
            if (rssi <= stations_[count_ - 1].rssi) {
                return;
            }
            target = &stations_[count_ - 1];
        }
        *target = StationInfo{};
    }

    target->frequency = frequency;
    target->rssi = rssi;
    if (programId != 0) {
        target->programId = programId;
    }
    if (programType != 0) {
        target->programType = programType;
    }
}

void StationManager::updateRds(uint16_t frequency, const RdsData& rds) {
    for (uint8_t i = 0; i < count_; ++i) {
        if (stations_[i].frequency != frequency) {
            continue;
        }

        if (rds.programId != 0) {
            stations_[i].programId = rds.programId;
        }
        stations_[i].programType = rds.programType;
        stations_[i].hasRds = rds.hasStationName || rds.hasRadioText;

        if (rds.hasStationName) {
            std::strncpy(
                stations_[i].name,
                rds.stationName,
                sizeof(stations_[i].name) - 1
            );
            stations_[i].name[sizeof(stations_[i].name) - 1] = '\0';
        }
        if (rds.hasRadioText) {
            std::strncpy(
                stations_[i].radioText,
                rds.radioText,
                sizeof(stations_[i].radioText) - 1
            );
            stations_[i].radioText[sizeof(stations_[i].radioText) - 1] = '\0';
        }
        return;
    }
}

void StationManager::sortBySignal() {
    for (uint8_t i = 0; i < count_; ++i) {
        for (uint8_t j = static_cast<uint8_t>(i + 1); j < count_; ++j) {
            if (stations_[j].rssi > stations_[i].rssi) {
                const StationInfo temporary = stations_[i];
                stations_[i] = stations_[j];
                stations_[j] = temporary;
            }
        }
    }
    if (count_ == 0) {
        selectedIndex_ = 0;
    } else if (selectedIndex_ >= count_) {
        selectedIndex_ = static_cast<uint8_t>(count_ - 1);
    }
}

const StationInfo* StationManager::at(uint8_t index) const {
    return index < count_ ? &stations_[index] : nullptr;
}

const StationInfo* StationManager::findByFrequency(uint16_t frequency) const {
    for (uint8_t i = 0; i < count_; ++i) {
        if (stations_[i].frequency == frequency) {
            return &stations_[i];
        }
    }
    return nullptr;
}

void StationManager::moveSelection(int8_t direction) {
    if (count_ == 0 || direction == 0) {
        return;
    }
    if (direction > 0) {
        selectedIndex_ = static_cast<uint8_t>(
            (selectedIndex_ + 1) % count_
        );
    } else {
        selectedIndex_ = selectedIndex_ == 0
            ? static_cast<uint8_t>(count_ - 1)
            : static_cast<uint8_t>(selectedIndex_ - 1);
    }
}

void StationManager::select(uint8_t index) {
    if (index < count_) {
        selectedIndex_ = index;
    }
}
