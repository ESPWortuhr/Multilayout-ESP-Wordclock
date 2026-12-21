#pragma once

#include "Modes/ModeEffect.h"
#include <math.h>

class AuroraEffect : public IModeEffect {
public:
    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const float t = state.frame * 0.048f;
        const float rows = state.rows > 0 ? state.rows : 1.f;
        const float x = normalizedCol(state, col);

        const float curtain = rows * (0.3f + 0.12f * sinf(x * 0.5f + t) +
                                      0.06f * sinf(x * 1.3f - t * 1.7f));
        const float distance = row - curtain;
        const float glow = distance < 0.f ? expf(distance * 9.f / rows)
                                          : expf(-distance / (rows * 0.45f));
        const float shimmer = 0.55f + 0.45f * sinf(x * 0.9f + t * 2.3f) *
                                          sinf(x * 0.31f - t * 0.8f);
        const float hue = distance < 0.f
                              ? 0.8f
                              : 0.36f + 0.1f * sinf(x * 0.25f + t * 0.4f) +
                                    0.08f * distance / rows;

        return HsbColor(unitPhase(hue), 1.f,
                        settings.brightness *
                            clampUnit(glow * clampUnit(shimmer)));
    }
};
