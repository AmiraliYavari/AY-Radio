#include "I2CBus.h"
#include <Wire.h>
#include "Config.h"

bool I2CBus::begin() {
    Wire.end();
    const bool lineFree = recover();
    if (!Wire.begin(Config::PIN_SDA, Config::PIN_SCL, Config::I2C_FREQUENCY_HZ)) {
        return false;
    }
    Wire.setTimeOut(Config::I2C_TIMEOUT_MS);
    return lineFree;
}

uint8_t I2CBus::probe(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission();
}

bool I2CBus::recover() {
    pinMode(Config::PIN_SDA, INPUT_PULLUP);
    pinMode(Config::PIN_SCL, INPUT_PULLUP);
    delayMicroseconds(10);

    if (digitalRead(Config::PIN_SDA) == HIGH && digitalRead(Config::PIN_SCL) == HIGH) {
        return true;
    }

    pinMode(Config::PIN_SCL, OUTPUT_OPEN_DRAIN);
    for (int i = 0; i < 9 && digitalRead(Config::PIN_SDA) == LOW; ++i) {
        digitalWrite(Config::PIN_SCL, LOW);
        delayMicroseconds(5);
        digitalWrite(Config::PIN_SCL, HIGH);
        delayMicroseconds(5);
    }

    pinMode(Config::PIN_SDA, OUTPUT_OPEN_DRAIN);
    digitalWrite(Config::PIN_SDA, LOW);
    delayMicroseconds(5);
    digitalWrite(Config::PIN_SDA, HIGH);
    delayMicroseconds(5);

    pinMode(Config::PIN_SDA, INPUT_PULLUP);
    pinMode(Config::PIN_SCL, INPUT_PULLUP);
    delayMicroseconds(10);
    return digitalRead(Config::PIN_SDA) == HIGH && digitalRead(Config::PIN_SCL) == HIGH;
}
