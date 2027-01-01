#pragma once

#include <Arduino.h>

struct RdsData {
    uint16_t programId = 0;
    uint8_t programType = 0;
    bool hasStationName = false;
    bool hasRadioText = false;
    bool updated = false;
    char stationName[9] = {};
    char radioText[65] = {};
};

class RdsDecoder {
public:
    bool process(uint16_t blockA, uint16_t blockB, uint16_t blockC, uint16_t blockD);
    void reset();
    const RdsData& data() const { return data_; }

private:
    static char decodeCharacter(uint8_t value);
    static void putPair(char* target, size_t capacity, size_t offset, uint16_t word);
    void clearRadioText();

    RdsData data_;
    bool textFlagValid_ = false;
    uint8_t textFlag_ = 0;
    uint8_t stationNameSegments_ = 0;
};
