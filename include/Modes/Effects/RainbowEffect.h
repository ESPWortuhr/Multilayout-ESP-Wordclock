#pragma once

#include "Modes/ModeEffect.h"

class RainbowEffect : public IModeEffect {
public:
    HsbColor color(const EffectState &state, uint8_t, uint8_t,
                   const EffectSettings &settings) const override {
        return HsbColor((state.frame % 360U) / 360.f, 1.f, settings.brightness);
    }
};
