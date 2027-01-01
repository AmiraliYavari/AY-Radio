#include "Rds.h"

#include <cstring>

char RdsDecoder::decodeCharacter(uint8_t value) {
    if (value == 0x0D) return '\0';
    if (value < 0x20 || value == 0x7F) return ' ';
    return value < 0x80 ? static_cast<char>(value) : '?';
}

void RdsDecoder::putPair(char* target, size_t capacity, size_t offset, uint16_t word) {
    if (target == nullptr || capacity == 0 || offset >= capacity - 1) return;

    const char first = decodeCharacter(static_cast<uint8_t>(word >> 8));
    const char second = decodeCharacter(static_cast<uint8_t>(word & 0xFF));

    if (first == '\0') {
        std::memset(target + offset, 0, capacity - offset);
        return;
    }

    target[offset] = first;
    if (offset + 1 < capacity - 1) {
        if (second == '\0') {
            std::memset(target + offset + 1, 0, capacity - offset - 1);
            return;
        }
        target[offset + 1] = second;
    }
    target[capacity - 1] = '\0';
}

void RdsDecoder::clearRadioText() {
    std::memset(data_.radioText, 0, sizeof(data_.radioText));
    data_.hasRadioText = false;
}

void RdsDecoder::reset() {
    data_ = RdsData{};
    textFlagValid_ = false;
    textFlag_ = 0;
    stationNameSegments_ = 0;
}

bool RdsDecoder::process(
    uint16_t blockA,
    uint16_t blockB,
    uint16_t blockC,
    uint16_t blockD
) {
    data_.updated = false;
    if (blockA == 0 || blockA == 0xFFFF || blockB == 0xFFFF) return false;

    if (data_.programId != 0 && data_.programId != blockA) reset();

    data_.programId = blockA;
    data_.programType = static_cast<uint8_t>((blockB >> 5) & 0x1F);

    const uint8_t groupType = static_cast<uint8_t>((blockB >> 12) & 0x0F);
    const bool versionB = (blockB & (1U << 11)) != 0;

    if (groupType == 0) {
        const uint8_t segment = static_cast<uint8_t>(blockB & 0x03);
        putPair(data_.stationName, sizeof(data_.stationName), segment * 2U, blockD);
        stationNameSegments_ |= static_cast<uint8_t>(1U << segment);
        data_.hasStationName =
            stationNameSegments_ == 0x0F && data_.stationName[0] != '\0';
        data_.updated = true;
    } else if (groupType == 2) {
        const uint8_t nextTextFlag = static_cast<uint8_t>((blockB >> 4) & 0x01);
        if (!textFlagValid_ || nextTextFlag != textFlag_) {
            clearRadioText();
            textFlag_ = nextTextFlag;
            textFlagValid_ = true;
        }

        const uint8_t segment = static_cast<uint8_t>(blockB & 0x0F);
        if (versionB) {
            putPair(data_.radioText, sizeof(data_.radioText), segment * 2U, blockD);
        } else {
            putPair(data_.radioText, sizeof(data_.radioText), segment * 4U, blockC);
            putPair(data_.radioText, sizeof(data_.radioText), segment * 4U + 2U, blockD);
        }
        data_.hasRadioText = data_.radioText[0] != '\0';
        data_.updated = true;
    }

    return data_.updated;
}
