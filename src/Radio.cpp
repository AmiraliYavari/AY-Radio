#include "Radio.h"

#include <Wire.h>
#include "Config.h"

bool Radio::begin(uint16_t initialFrequency) {
    ready_ = false;
    seeking_ = false;

    // RDA5807M direct-register access uses the 7-bit address 0x11.
    powerConfig_ = POWER_DHIZ | POWER_DMUTE | POWER_ENABLE;
    if (Config::RADIO_FORCE_MONO) {
        powerConfig_ |= POWER_MONO;
    }

    if (!writeRegister(REG_POWERCFG, powerConfig_)) {
        return false;
    }

    delay(100); // Allow the tuner reference oscillator to stabilize.

    // INT_MODE=0, SEEKTH=8, LNA_PORT_SEL=2 (LNA input P), volume=0.
    systemConfig2_ = 0x0880;
    if (!writeRegister(REG_SYSCONFIG2, systemConfig2_)) {
        return false;
    }

    ready_ = true;
    if (!setFrequency(initialFrequency)) {
        ready_ = false;
        return false;
    }
    return true;
}

bool Radio::writeRegister(uint8_t reg, uint16_t value) {
    Wire.beginTransmission(Config::ADDR_RDA_RANDOM);
    Wire.write(reg);
    Wire.write(static_cast<uint8_t>(value >> 8));
    Wire.write(static_cast<uint8_t>(value & 0xFF));
    return Wire.endTransmission() == 0;
}

bool Radio::readRegister(uint8_t reg, uint16_t& value) {
    Wire.beginTransmission(Config::ADDR_RDA_RANDOM);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    const uint8_t received = Wire.requestFrom(
        static_cast<uint8_t>(Config::ADDR_RDA_RANDOM),
        static_cast<uint8_t>(2)
    );
    if (received != 2 || Wire.available() < 2) {
        while (Wire.available()) {
            Wire.read();
        }
        return false;
    }

    const uint8_t highByte = static_cast<uint8_t>(Wire.read());
    const uint8_t lowByte = static_cast<uint8_t>(Wire.read());
    value = (static_cast<uint16_t>(highByte) << 8) | lowByte;
    return true;
}

bool Radio::setFrequency(uint16_t frequency) {
    if (!ready_ ||
        frequency < Config::FM_MIN_FREQUENCY ||
        frequency > Config::FM_MAX_FREQUENCY ||
        ((frequency - Config::FM_REGISTER_BASE) % Config::FM_STEP) != 0) {
        return false;
    }

    if (seeking_ && !cancelSeek()) {
        return false;
    }

    const uint16_t channel = static_cast<uint16_t>(
        (frequency - Config::FM_REGISTER_BASE) / Config::FM_STEP
    );
    const uint16_t channelWord = static_cast<uint16_t>(channel << 6);

    if (!writeRegister(REG_CHANNEL, channelWord | CHANNEL_TUNE)) {
        return false;
    }

    const uint32_t startedAt = millis();
    while (millis() - startedAt < Config::RADIO_TUNE_TIMEOUT_MS) {
        uint16_t status = 0;
        if (readRegister(REG_STATUS, status) && (status & STATUS_STC)) {
            if (!writeRegister(REG_CHANNEL, channelWord)) {
                return false;
            }
            frequency_ = frequency;
            return true;
        }
        delay(5);
    }

    // Leave the chip in a defined state after a timeout.
    writeRegister(REG_CHANNEL, channelWord);
    return false;
}

bool Radio::stepFrequency(bool upward) {
    if (!ready_) {
        return false;
    }

    uint16_t next = frequency_;
    if (upward) {
        next = (frequency_ >= Config::FM_MAX_FREQUENCY)
            ? Config::FM_MIN_FREQUENCY
            : static_cast<uint16_t>(frequency_ + Config::FM_STEP);
    } else {
        next = (frequency_ <= Config::FM_MIN_FREQUENCY)
            ? Config::FM_MAX_FREQUENCY
            : static_cast<uint16_t>(frequency_ - Config::FM_STEP);
    }
    return setFrequency(next);
}

bool Radio::startSeek(bool upward, bool stopAtBandEdge) {
    if (!ready_ || seeking_) {
        return false;
    }

    powerConfig_ &= static_cast<uint16_t>(
        ~(POWER_SEEK | POWER_SEEKUP | POWER_SKMODE)
    );
    if (upward) {
        powerConfig_ |= POWER_SEEKUP;
    }
    if (stopAtBandEdge) {
        powerConfig_ |= POWER_SKMODE;
    }
    powerConfig_ |= POWER_SEEK;

    if (!writeRegister(REG_POWERCFG, powerConfig_)) {
        powerConfig_ &= static_cast<uint16_t>(~POWER_SEEK);
        return false;
    }

    seeking_ = true;
    seekStartedAt_ = millis();
    return true;
}

bool Radio::cancelSeek() {
    powerConfig_ &= static_cast<uint16_t>(~POWER_SEEK);
    seeking_ = false;
    return writeRegister(REG_POWERCFG, powerConfig_);
}

void Radio::stopSeek() {
    if (seeking_) {
        cancelSeek();
    }
}

SeekResult Radio::pollSeek() {
    if (!seeking_) {
        return SeekResult::Idle;
    }

    if (millis() - seekStartedAt_ >= Config::RADIO_SEEK_TIMEOUT_MS) {
        cancelSeek();
        return SeekResult::Timeout;
    }

    uint16_t status = 0;
    if (!readRegister(REG_STATUS, status)) {
        return SeekResult::Error;
    }
    if ((status & STATUS_STC) == 0) {
        return SeekResult::Pending;
    }

    const bool bandLimit = (status & STATUS_SFBL) != 0;
    const uint16_t channel = status & STATUS_CHANNEL_MASK;
    frequency_ = static_cast<uint16_t>(
        Config::FM_REGISTER_BASE + channel * Config::FM_STEP
    );

    if (!cancelSeek()) {
        return SeekResult::Error;
    }

    return bandLimit ? SeekResult::BandLimit : SeekResult::Found;
}

bool Radio::readStatus(RadioStatus& status) {
    if (!ready_) {
        return false;
    }

    uint16_t channelStatus = 0;
    uint16_t rssiStatus = 0;
    if (!readRegister(REG_STATUS, channelStatus) ||
        !readRegister(REG_STATUS_RSSI, rssiStatus)) {
        return false;
    }

    const uint16_t channel = channelStatus & STATUS_CHANNEL_MASK;
    status.frequency = static_cast<uint16_t>(
        Config::FM_REGISTER_BASE + channel * Config::FM_STEP
    );
    status.rssi = static_cast<uint8_t>((rssiStatus & RSSI_MASK) >> 9);
    status.stereo = (channelStatus & STATUS_STEREO) != 0;
    status.stationValid = (rssiStatus & FM_TRUE) != 0;
    status.seeking = seeking_;
    return true;
}

void Radio::setOutputVolume(uint8_t volume) {
    if (!ready_) {
        return;
    }
    if (volume > 15) {
        volume = 15;
    }

    systemConfig2_ = static_cast<uint16_t>(
        (systemConfig2_ & 0xFFF0U) | (volume & 0x0FU)
    );
    writeRegister(REG_SYSCONFIG2, systemConfig2_);
}

void Radio::setOutputMute(bool muted) {
    if (!ready_) {
        return;
    }

    if (muted) {
        powerConfig_ &= static_cast<uint16_t>(~POWER_DMUTE);
    } else {
        powerConfig_ |= POWER_DMUTE;
    }

    // Preserve the SEEK bit if a search is currently in progress.
    writeRegister(REG_POWERCFG, powerConfig_);
}
