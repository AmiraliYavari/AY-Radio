#include "I2CBus.h"

#include <Wire.h>
#include "Config.h"

bool I2CBus::begin() {
    ready_ = false;
    Wire.end();

    const bool linesReleased = recover();
    const bool started = Wire.begin(
        Config::PIN_SDA,
        Config::PIN_SCL,
        Config::I2C_FREQUENCY_HZ
    );

    if (!started) {
        return false;
    }

    Wire.setTimeOut(Config::I2C_TIMEOUT_MS);
    ready_ = true;
    return linesReleased;
}

uint8_t I2CBus::probe(uint8_t address) {
    if (!ready_) {
        return 4;
    }

    Wire.beginTransmission(address);
    return Wire.endTransmission();
}

bool I2CBus::recover() {
    pinMode(Config::PIN_SDA, INPUT_PULLUP);
    pinMode(Config::PIN_SCL, INPUT_PULLUP);
    delayMicroseconds(10);

    if (digitalRead(Config::PIN_SDA) == HIGH &&
        digitalRead(Config::PIN_SCL) == HIGH) {
        return true;
    }

    // Clock up to nine pulses so a slave can finish an interrupted transfer.
    pinMode(Config::PIN_SCL, OUTPUT_OPEN_DRAIN);
    for (uint8_t pulse = 0;
         pulse < 9 && digitalRead(Config::PIN_SDA) == LOW;
         ++pulse) {
        digitalWrite(Config::PIN_SCL, LOW);
        delayMicroseconds(5);
        digitalWrite(Config::PIN_SCL, HIGH);
        delayMicroseconds(5);
    }

    // Generate a STOP condition, then release both lines.
    pinMode(Config::PIN_SDA, OUTPUT_OPEN_DRAIN);
    digitalWrite(Config::PIN_SDA, LOW);
    delayMicroseconds(5);
    digitalWrite(Config::PIN_SCL, HIGH);
    delayMicroseconds(5);
    digitalWrite(Config::PIN_SDA, HIGH);
    delayMicroseconds(5);

    pinMode(Config::PIN_SDA, INPUT_PULLUP);
    pinMode(Config::PIN_SCL, INPUT_PULLUP);
    delayMicroseconds(10);

    return digitalRead(Config::PIN_SDA) == HIGH &&
           digitalRead(Config::PIN_SCL) == HIGH;
}
