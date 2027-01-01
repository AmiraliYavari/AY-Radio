#pragma once

#include <Arduino.h>

class I2CBus {
public:
    // Initializes Wire and attempts to release a bus left in a stuck state.
    bool begin();

    // Returns the Wire endTransmission status (zero means ACK).
    uint8_t probe(uint8_t address);
    bool isPresent(uint8_t address) { return probe(address) == 0; }

private:
    bool recover();
    bool ready_ = false;
};
