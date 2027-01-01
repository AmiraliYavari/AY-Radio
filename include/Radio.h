#pragma once

#include <Arduino.h>
#include "Audio.h"
#include "Rds.h"

enum class SeekResult : uint8_t {
    Idle,
    Pending,
    Found,
    BandLimit,
    Error,
    Timeout
};

struct RadioStatus {
    uint16_t frequency = 0;
    uint8_t rssi = 0;
    bool stereo = false;
    bool stationValid = false;
    bool seeking = false;
};

class Radio : public IVolumeOutput {
public:
    bool begin(uint16_t initialFrequency);
    bool ready() const { return ready_; }

    bool setFrequency(uint16_t frequency);
    bool stepFrequency(bool upward);

    bool startSeek(bool upward, bool stopAtBandEdge = false);
    SeekResult pollSeek();
    void stopSeek();
    bool isSeeking() const { return seeking_; }

    bool readStatus(RadioStatus& status);
    bool pollRds();
    const RdsData& rdsData() const { return rdsDecoder_.data(); }
    uint16_t frequency() const { return frequency_; }

    void setOutputVolume(uint8_t volume) override;
    void setOutputMute(bool muted) override;

private:
    bool writeRegister(uint8_t reg, uint16_t value);
    bool readRegister(uint8_t reg, uint16_t& value);
    bool cancelSeek();

    static constexpr uint8_t REG_POWERCFG = 0x02;
    static constexpr uint8_t REG_CHANNEL = 0x03;
    static constexpr uint8_t REG_SYSCONFIG2 = 0x05;
    static constexpr uint8_t REG_STATUS = 0x0A;
    static constexpr uint8_t REG_STATUS_RSSI = 0x0B;

    static constexpr uint16_t POWER_DHIZ = 1U << 15;
    static constexpr uint16_t POWER_DMUTE = 1U << 14;
    static constexpr uint16_t POWER_MONO = 1U << 13;
    static constexpr uint16_t POWER_RDS_ENABLE = 1U << 3;
    static constexpr uint16_t POWER_SEEKUP = 1U << 9;
    static constexpr uint16_t POWER_SEEK = 1U << 8;
    static constexpr uint16_t POWER_SKMODE = 1U << 7;
    static constexpr uint16_t POWER_ENABLE = 1U;

    static constexpr uint16_t CHANNEL_TUNE = 1U << 4;
    static constexpr uint16_t STATUS_STC = 1U << 14;
    static constexpr uint16_t STATUS_SFBL = 1U << 13;
    static constexpr uint16_t STATUS_STEREO = 1U << 10;
    static constexpr uint16_t STATUS_RDS_READY = 1U << 15;
    static constexpr uint16_t STATUS_CHANNEL_MASK = 0x03FF;
    static constexpr uint16_t RSSI_MASK = 0xFE00;
    static constexpr uint16_t FM_TRUE = 1U << 8;

    uint16_t powerConfig_ = 0;
    uint16_t systemConfig2_ = 0x0880;
    uint16_t frequency_ = 0;
    uint32_t seekStartedAt_ = 0;
    bool ready_ = false;
    bool seeking_ = false;
    RdsDecoder rdsDecoder_;
};
