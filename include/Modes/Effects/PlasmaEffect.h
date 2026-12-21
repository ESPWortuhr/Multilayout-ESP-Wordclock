#pragma once

#include "Modes/ModeEffect.h"
#include <math.h>

class PlasmaEffect : public IModeEffect {
public:
    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const float t = state.frame * 0.08f;
        const float x = normalizedCol(state, col);
        const float y = normalizedRow(state, row);
        const float dx = x - 5.5f + 3.f * sinf(t * 0.37f);
        const float dy = y - 5.f + 3.f * cosf(t * 0.29f);

        const float value = sinf(x * 0.55f + t) + sinf(y * 0.45f - t * 1.3f) +
                            sinf((x + y) * 0.32f + t * 0.7f) +
                            sinf(sqrtf(dx * dx + dy * dy) * 0.7f - t * 1.1f);

        return HsbColor(unitPhase(value / 8.f + t * 0.02f), 1.f,
                        settings.brightness);
    }
};
