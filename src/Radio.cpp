#include "Radio.h"

#include <Wire.h>
#include "Config.h"

bool Radio::begin(uint16_t initialFrequency) {
    ready_ = false;
    seeking_ = false;
    rdsDecoder_.reset();

    powerConfig_ = POWER_DHIZ | POWER_DMUTE | POWER_ENABLE;
    if (Config::RADIO_FORCE_MONO) powerConfig_ |= POWER_MONO;
    if (Config::ENABLE_RDS) powerConfig_ |= POWER_RDS_ENABLE;
    if (!writeRegister(REG_POWERCFG, powerConfig_)) return false;

    delay(100);
    systemConfig2_ = 0x0880; // INT_MODE=0, SEEKTH=8, LNA=P, volume=0.
    if (!writeRegister(REG_SYSCONFIG2, systemConfig2_)) return false;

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
    if (Wire.endTransmission(false) != 0) return false;

    const uint8_t received = Wire.requestFrom(
        static_cast<uint8_t>(Config::ADDR_RDA_RANDOM),
        static_cast<uint8_t>(2)
    );
    if (received != 2 || Wire.available() < 2) {
        while (Wire.available()) Wire.read();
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
        ((frequency - Config::FM_REGISTER_BASE) % Config::FM_STEP) != 0) return false;

    if (seeking_ && !cancelSeek()) return false;

    const uint16_t channel = static_cast<uint16_t>(
        (frequency - Config::FM_REGISTER_BASE) / Config::FM_STEP
    );
    const uint16_t channelWord = static_cast<uint16_t>(channel << 6);
    if (!writeRegister(REG_CHANNEL, channelWord | CHANNEL_TUNE)) return false;

    const uint32_t startedAt = millis();
    while (millis() - startedAt < Config::RADIO_TUNE_TIMEOUT_MS) {
        uint16_t status = 0;
        if (readRegister(REG_STATUS, status) && (status & STATUS_STC)) {
            if (!writeRegister(REG_CHANNEL, channelWord)) return false;
            frequency_ = frequency;
            rdsDecoder_.reset();
            return true;
        }
        delay(5);
    }

    writeRegister(REG_CHANNEL, channelWord);
    return false;
}

bool Radio::stepFrequency(bool upward) {
    if (!ready_) return false;
    const uint16_t next = upward
        ? (frequency_ >= Config::FM_MAX_FREQUENCY
            ? Config::FM_MIN_FREQUENCY
            : static_cast<uint16_t>(frequency_ + Config::FM_STEP))
        : (frequency_ <= Config::FM_MIN_FREQUENCY
            ? Config::FM_MAX_FREQUENCY
            : static_cast<uint16_t>(frequency_ - Config::FM_STEP));
    return setFrequency(next);
}

bool Radio::startSeek(bool upward, bool stopAtBandEdge) {
    if (!ready_ || seeking_) return false;
    powerConfig_ &= static_cast<uint16_t>(~(POWER_SEEK | POWER_SEEKUP | POWER_SKMODE));
    if (upward) powerConfig_ |= POWER_SEEKUP;
    if (stopAtBandEdge) powerConfig_ |= POWER_SKMODE;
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
    if (seeking_) cancelSeek();
}

SeekResult Radio::pollSeek() {
    if (!seeking_) return SeekResult::Idle;
    if (millis() - seekStartedAt_ >= Config::RADIO_SEEK_TIMEOUT_MS) {
        cancelSeek();
        return SeekResult::Timeout;
    }

    uint16_t status = 0;
    if (!readRegister(REG_STATUS, status)) return SeekResult::Error;
    if ((status & STATUS_STC) == 0) return SeekResult::Pending;

    const bool bandLimit = (status & STATUS_SFBL) != 0;
    const uint16_t channel = status & STATUS_CHANNEL_MASK;
    frequency_ = static_cast<uint16_t>(
        Config::FM_REGISTER_BASE + channel * Config::FM_STEP
    );
    if (!cancelSeek()) return SeekResult::Error;
    rdsDecoder_.reset();
    return bandLimit ? SeekResult::BandLimit : SeekResult::Found;
}

bool Radio::readStatus(RadioStatus& status) {
    if (!ready_) return false;
    uint16_t channelStatus = 0;
    uint16_t rssiStatus = 0;
    if (!readRegister(REG_STATUS, channelStatus) ||
        !readRegister(REG_STATUS_RSSI, rssiStatus)) return false;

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

bool Radio::pollRds() {
    if (!ready_ || !Config::ENABLE_RDS) return false;

    const uint8_t received = Wire.requestFrom(
        static_cast<uint8_t>(Config::ADDR_RDA_SEQUENTIAL),
        static_cast<uint8_t>(12)
    );
    if (received != 12 || Wire.available() < 12) {
        while (Wire.available()) Wire.read();
        return false;
    }

    uint16_t registers[6] = {};
    for (uint8_t index = 0; index < 6; ++index) {
        const uint8_t highByte = static_cast<uint8_t>(Wire.read());
        const uint8_t lowByte = static_cast<uint8_t>(Wire.read());
        registers[index] = (static_cast<uint16_t>(highByte) << 8) | lowByte;
    }

    if ((registers[0] & STATUS_RDS_READY) == 0) return false;
    const uint8_t blockAErrors = static_cast<uint8_t>((registers[1] >> 2) & 0x03);
    const uint8_t blockBErrors = static_cast<uint8_t>(registers[1] & 0x03);
    if (blockAErrors == 3 || blockBErrors == 3) return false;

    return rdsDecoder_.process(registers[2], registers[3], registers[4], registers[5]);
}

void Radio::setOutputVolume(uint8_t volume) {
    if (!ready_) return;
    if (volume > 15) volume = 15;
    systemConfig2_ = static_cast<uint16_t>(
        (systemConfig2_ & 0xFFF0U) | (volume & 0x0FU)
    );
    writeRegister(REG_SYSCONFIG2, systemConfig2_);
}

void Radio::setOutputMute(bool muted) {
    if (!ready_) return;
    if (muted) powerConfig_ &= static_cast<uint16_t>(~POWER_DMUTE);
    else powerConfig_ |= POWER_DMUTE;
    writeRegister(REG_POWERCFG, powerConfig_);
}
