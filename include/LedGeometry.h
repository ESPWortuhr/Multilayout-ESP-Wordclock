#pragma once
#include "WordClockTypes/ClockType.hpp"

struct LedGeometry {
    uint16_t ringStart;
    uint16_t installed;
    uint16_t transmitted;
    bool legacyMinutes;
};

inline LedGeometry ledGeometry(ClockType &layout, uint16_t ringLeds,
                               bool legacyWiring) {
    uint16_t matrixEnd = layout.minimumMatrixPixels();
    for (uint8_t row = 0; row < layout.rowsWordMatrix(); ++row) {
        for (uint8_t col = 0; col < layout.colsWordMatrix(); ++col) {
            const uint16_t end = layout.getFrontMatrixIndex(row, col) + 1;
            if (end > matrixEnd)
                matrixEnd = end;
        }
    }
    matrixEnd *= getLedsPerLetter(G.buildTypeDef);
    const bool useConfiguredRingStart =
        SECONDS_RING_START_LED > 114 && layout.rowsWordMatrix() == 10 &&
        layout.colsWordMatrix() == 11 &&
        G.buildTypeDef == BuildTypeDef::Normal && matrixEnd == 110;

    if (legacyWiring && matrixEnd <= 110) {
        const uint16_t start =
            useConfiguredRingStart ? SECONDS_RING_START_LED - 1 : 114;
        const uint16_t installed = start + ringLeds;
        // Also send black to the end of a formerly 120-pixel legacy ring.
        return {start, installed, installed < 234 ? uint16_t(234) : installed,
                true};
    }

    uint16_t frontEnd = matrixEnd;
    const MinuteVariant modes[] = {MinuteVariant::LED4x,
                                   MinuteVariant::Corners};
    for (const MinuteVariant mode : modes) {
        const bool fourMinuteLeds = mode == MinuteVariant::LED4x;
        if (!layout.supportsMinuteVariant(mode) &&
            !(fourMinuteLeds && layout.hasMinuteInWords()))
            continue;
        uint16_t indices[4]{};
        layout.getMinuteArray(indices, fourMinuteLeds ? 0 : 2);
        for (uint16_t index : indices) {
            const uint16_t end = index + 1;
            if (end > frontEnd)
                frontEnd = end;
        }
    }
    if (useConfiguredRingStart && frontEnd < SECONDS_RING_START_LED - 1) {
        frontEnd = SECONDS_RING_START_LED - 1;
    }
    const uint16_t installed = frontEnd + ringLeds;
    return {frontEnd, installed, installed, false};
}
