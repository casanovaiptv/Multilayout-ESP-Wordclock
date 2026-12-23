#pragma once

#include "HardwareSettings.h"

namespace basicSettings {
// This independent record contains only the fields in Basic settings.
// In particular, changing the power limit never modifies this snapshot.
constexpr uint32_t Signature = 0x54474201;
constexpr uint8_t HardwareFlags =
    hardwareSettings::RingEnabled | hardwareSettings::RingReverse |
    hardwareSettings::LegacyWiring | hardwareSettings::WpsEnabled;

struct Profile {
    uint32_t signature = Signature;
    uint16_t ringCount = 0;
    uint16_t ringOffset = 0;
    uint8_t layout = 0;
    uint8_t build = 0;
    uint8_t variants = 0;
    uint8_t flags = 0;
    uint8_t wpsPin = 255;
    uint8_t reserved = 0;
    uint16_t checksum = 0;

    bool valid() const {
        return signature == Signature && ringCount > 0 &&
               ringCount <= SecondsRingMapping::MaxCount &&
               ringOffset < ringCount && layout != 0 && build <= 4 &&
               (variants & ~63) == 0 && (flags & ~HardwareFlags) == 0 &&
               reserved == 0;
    }

    Profile sealed() const {
        Profile record = *this;
        uint16_t crc = 0xFFFF;
        const uint16_t values[] = {uint16_t(signature >> 16),
                                   uint16_t(signature),
                                   ringCount,
                                   ringOffset,
                                   uint16_t((layout << 8) | build),
                                   uint16_t((variants << 8) | flags),
                                   uint16_t((wpsPin << 8) | reserved)};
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

    void restoreHardware(hardwareSettings::Settings &settings) const {
        settings.ringCount = ringCount;
        settings.ringOffset = ringOffset;
        settings.wpsPin = wpsPin;
        settings.flags = (settings.flags & ~HardwareFlags) | flags;
        settings = settings.sealed();
    }
};

static_assert(sizeof(Profile) == 16, "Basic settings record size changed");
} // namespace basicSettings
