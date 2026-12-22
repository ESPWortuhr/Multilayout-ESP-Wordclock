#pragma once

#include "Modes/FastMath.h"
#include "Modes/ModeEffect.h"
#include <math.h>

class SpiralEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        const float advance[PHASES] = {0.03f, 0.004f};
        advancePhases(state.data.spiral.phase, advance, PHASES);
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const float *phase = state.data.spiral.phase;
        const float dRow = normalizedRow(state, row) - 4.5f;
        const float dCol = normalizedCol(state, col) - 5.f;
        const float distance = sqrtf(dRow * dRow + dCol * dCol);

        const float wave = sinTurns(ARMS * turnsTowards(dRow, dCol) +
                                    distance * 0.13f - phase[ROTATION]);
        return HsbColor(unitPhase(distance * 0.07f + phase[HUE]), 1.f,
                        settings.brightness * clampUnit(0.35f + 0.8f * wave));
    }

private:
    enum : uint8_t { ARMS = 2 };
    enum Phase : uint8_t { ROTATION, HUE, PHASES };
};
