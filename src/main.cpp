// AY Radio — مرحله ۱: راه‌اندازی ESP32 و I2C
#include <Arduino.h>
#include "Config.h"
#include "I2CBus.h"

namespace {

I2CBus bus;

constexpr uint8_t FIRST_ADDRESS = 0x08;
constexpr uint8_t LAST_ADDRESS = 0x77;

uint8_t scanAddress = FIRST_ADDRESS;
uint8_t found = 0;
bool scanning = false;
bool busOk = false;
bool oledSeen = false;
bool radioSeen = false;
uint32_t lastScanEnd = 0;
uint32_t lastBeat = 0;

void startScan() {
    busOk = bus.begin();
    if (!busOk) {
        Serial.println("[I2C] ERROR: bus stuck (SDA/SCL low). Check wiring.");
        lastScanEnd = millis();
        return;
    }
    scanAddress = FIRST_ADDRESS;
    found = 0;
    oledSeen = false;
    radioSeen = false;
    scanning = true;
    Serial.println("\n[I2C] Scanning...");
}

void finishScan() {
    scanning = false;
    lastScanEnd = millis();
    Serial.printf("[I2C] %u address(es) found\n", found);
    Serial.printf("  OLED  SSD1306 : %s\n", oledSeen ? "OK" : "NOT FOUND");
    Serial.printf("  Radio RDA5807M: %s\n", radioSeen ? "OK" : "NOT FOUND");
    if (oledSeen && radioSeen) {
        Serial.println("  >>> STAGE 1 PASSED <<<");
    }
}

// در هر دور loop فقط یک آدرس بررسی می‌شود تا برنامه قفل نشود.
void scanStep() {
    const uint8_t result = bus.probe(scanAddress);
    if (result == 0) {
        ++found;
        Serial.printf("  device at 0x%02X\n", scanAddress);
        if (scanAddress == Config::ADDR_OLED) oledSeen = true;
        if (scanAddress == Config::ADDR_RDA_SEQUENTIAL ||
            scanAddress == Config::ADDR_RDA_RANDOM) {
            radioSeen = true;
        }
    } else if (result == 5) {  // timeout
        Serial.println("[I2C] ERROR: timeout, scan aborted.");
        scanning = false;
        lastScanEnd = millis();
        return;
    }

    if (scanAddress++ >= LAST_ADDRESS) finishScan();
}

}  // namespace

void setup() {
    Serial.begin(Config::SERIAL_BAUD);
    pinMode(Config::PIN_STATUS_LED, OUTPUT);
    Serial.println("\nAY Radio - stage 1");
    startScan();
}

void loop() {
    const uint32_t now = millis();

    if (now - lastBeat >= Config::HEARTBEAT_MS) {
        lastBeat = now;
        digitalWrite(Config::PIN_STATUS_LED, !digitalRead(Config::PIN_STATUS_LED));
    }

    if (scanning) {
        scanStep();
    } else if (now - lastScanEnd >= Config::RESCAN_PERIOD_MS) {
        startScan();
    }
}
