#pragma once

#include "WordClockTypes/ClockType.hpp"

struct LedGeometry {
    uint16_t ringStart;
    uint16_t installed;
};

inline LedGeometry ledGeometry(ClockType &layout, uint16_t ringLeds) {
    const uint16_t ringStart = layout.firstRingPixel();
    const uint16_t frontEnd = layout.numPixelsFront();
    const uint16_t ringEnd = ringLeds ? ringStart + ringLeds : 0;
    const uint16_t installed = ringEnd > frontEnd ? ringEnd : frontEnd;
    return {ringStart, installed};
}
