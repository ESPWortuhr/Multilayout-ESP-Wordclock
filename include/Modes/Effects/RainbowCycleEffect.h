#pragma once

#include "Modes/ModeEffect.h"
#include <math.h>

class RainbowCycleEffect : public IModeEffect {
public:
    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const uint16_t pixels = static_cast<uint16_t>(state.rows) * state.cols;
        const float hueStep = 360.f / (pixels > 0 ? pixels : 1);
        const uint16_t pixel = static_cast<uint16_t>(row) * state.cols + col;
        const float hue =
            fmodf((state.frame % 360U) + pixel * hueStep, 360.f) / 360.f;

        return HsbColor(hue, 1.f, settings.brightness);
    }
};
