#pragma once

#include "Modes/FastMath.h"
#include "Modes/ModeEffect.h"
#include <math.h>

class AuroraEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        const float turn = 0.15915494f;
        const float t = 0.048f;
        const float advance[PHASES] = {t * turn, 1.7f * t * turn,
                                       2.3f * t * turn, 0.8f * t * turn,
                                       0.4f * t * turn};
        AuroraState &aurora = state.data.aurora;
        const float *phase = aurora.phase;
        const float rows = state.rows > 0 ? state.rows : 1.f;

        for (uint8_t col = 0; col < state.cols; col++) {
            const float x = normalizedCol(state, col) * turn;
            aurora.curtain[col] =
                rows * (0.3f + 0.12f * sinTurns(x * 0.5f + phase[SWAY]) +
                        0.06f * sinTurns(x * 1.3f - phase[RIPPLE]));
            aurora.shimmer[col] =
                clampUnit(0.55f + 0.45f * sinTurns(x * 0.9f + phase[FLICKER]) *
                                      sinTurns(x * 0.31f - phase[DRIFT]));
            aurora.hueBase[col] =
                0.36f + 0.1f * sinTurns(x * 0.25f + phase[TINT]);
        }

        advancePhases(aurora.phase, advance, PHASES);
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const AuroraState &aurora = state.data.aurora;
        const float rows = state.rows > 0 ? state.rows : 1.f;
        const float distance = row - aurora.curtain[col];

        const float glow = distance < 0.f ? expf(distance * 9.f / rows)
                                          : expf(-distance / (rows * 0.45f));
        const float hue = distance < 0.f
                              ? 0.8f
                              : aurora.hueBase[col] + 0.08f * distance / rows;

        return HsbColor(unitPhase(hue), 1.f,
                        settings.brightness *
                            clampUnit(glow * aurora.shimmer[col]));
    }

private:
    enum Phase : uint8_t { SWAY, RIPPLE, FLICKER, DRIFT, TINT, PHASES };
};
