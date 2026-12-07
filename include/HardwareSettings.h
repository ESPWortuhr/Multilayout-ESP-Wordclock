#pragma once

#include "Config.h"
#include <stdint.h>

namespace hardwareSettings {
constexpr uint16_t StorageAddress = 480;
constexpr uint32_t Signature = 0x57434801;
constexpr uint8_t RingEnabled = 1;
constexpr uint8_t RingReverse = 2;
constexpr uint8_t LegacyWiring = 4;
constexpr uint8_t PowerEnabled = 8;
constexpr uint8_t WpsEnabled = 16;
constexpr uint8_t KnownFlags = 31;
constexpr uint16_t DefaultRingCount = SECONDS_RING_LED_COUNT;
constexpr uint16_t MaxRingCount = 200;
constexpr uint16_t DefaultRingOffset = SECONDS_RING_OFFSET;
constexpr uint16_t DefaultSupplyMa = 2000;
constexpr uint16_t DefaultReserveMa = 300;
constexpr uint16_t MaxPowerMa = 60000;
constexpr uint8_t PinDisabled = 255;

struct Settings {
    uint32_t signature = Signature;
    uint16_t ringCount = DefaultRingCount;
    uint16_t ringOffset = DefaultRingOffset;
    uint16_t supplyMa = DefaultSupplyMa;
    uint16_t reserveMa = DefaultReserveMa;
    uint8_t flags = 0;
    uint8_t wpsPin = PinDisabled;
    uint16_t checksum = 0;

    bool has(uint8_t flag) const { return (flags & flag) != 0; }

    bool valid() const {
        return signature == Signature && ringCount > 0 &&
               ringCount <= MaxRingCount && ringOffset < ringCount &&
               supplyMa > 0 && supplyMa <= MaxPowerMa &&
               reserveMa <= supplyMa && (flags & ~KnownFlags) == 0;
    }

    Settings sealed() const {
        Settings record = *this;
        uint16_t crc = 0xFFFF;
        const uint16_t values[] = {uint16_t(signature >> 16),
                                   uint16_t(signature),
                                   ringCount,
                                   ringOffset,
                                   supplyMa,
                                   reserveMa,
                                   uint16_t((flags << 8) | wpsPin)};
        for (uint16_t value : values) {
            crc ^= value;
            for (uint8_t bit = 0; bit < 16; ++bit) {
                crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
            }
        }
        record.checksum = crc;
        return record;
    }

    bool storedValid() const {
        return valid() && checksum == sealed().checksum;
    }
};

static_assert(sizeof(Settings) == 16, "EEPROM extension size changed");

inline Settings factoryDefaults() {
    Settings result;
    if (SECONDS_RING_ENABLED)
        result.flags |= RingEnabled;
    if (SECONDS_RING_REVERSE)
        result.flags |= RingReverse;
    return result.sealed();
}

inline Settings migrate(uint8_t layout, uint8_t legacyRingLeds) {
    (void)layout;
    Settings result;
    if (legacyRingLeds > 0 && legacyRingLeds <= MaxRingCount) {
        result.flags |= RingEnabled;
        result.ringCount = legacyRingLeds;
        result.ringOffset = legacyRingLeds / 8;
    }
    return result;
}

inline uint8_t canonicalLayout(uint8_t layout) { return layout; }
} // namespace hardwareSettings
