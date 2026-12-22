#pragma once

#include "Modes/FastMath.h"
#include "Modes/ModeEffect.h"
#include <math.h>

class OceanEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        const float advance[PHASES] = {0.02f, 0.013f, 0.03f};
        OceanState &ocean = state.data.ocean;

        for (uint8_t col = 0; col < state.cols; col++) {
            const float x = normalizedCol(state, col);
            ocean.surface[col] =
                state.rows *
                (0.42f + 0.13f * sinTurns(x * 0.09f - ocean.phase[SWELL]) +
                 0.06f * sinTurns(x * 0.17f + ocean.phase[CHOP]));
        }
        advancePhases(ocean.phase, advance, PHASES);
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const OceanState &ocean = state.data.ocean;
        const float depth = row - ocean.surface[col];
        if (depth <= -1.f) {
            return HsbColor(0.6f, 1.f, 0.f);
        }
        if (depth < 1.f) {
            return HsbColor(0.52f, 0.35f,
                            settings.brightness * clampUnit(depth + 1.f));
        }

        const float glitter =
            sinTurns(normalizedCol(state, col) * 0.21f +
                     normalizedRow(state, row) * 0.33f - ocean.phase[GLITTER]);
        const float light = 0.65f - 0.6f * depth / state.rows + 0.12f * glitter;
        return HsbColor(0.55f + 0.1f * depth / state.rows, 1.f,
                        settings.brightness * clampUnit(light));
    }

private:
    enum Phase : uint8_t { SWELL, CHOP, GLITTER, PHASES };
};
