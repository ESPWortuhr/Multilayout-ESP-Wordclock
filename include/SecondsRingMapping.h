#pragma once

#include <stdint.h>

namespace SecondsRingMapping {

inline uint16_t stepOffset(uint16_t offset, uint16_t count, bool forward) {
    if (!count)
        return 0;
    return (uint32_t(offset) + (forward ? 1 : count - 1)) % count;
}

inline uint16_t physicalIndex(uint16_t sector, uint16_t count, uint16_t offset,
                              bool reverse) {
    if (!count)
        return 0;
    const uint32_t position = sector % count;
    return (uint32_t(offset % count) +
            (reverse ? count - position : position)) %
           count;
}

inline uint16_t sectorAt(uint32_t elapsedMs, uint16_t count) {
    return uint32_t(elapsedMs % 60000UL) * count / 60000UL;
}

} // namespace SecondsRingMapping
