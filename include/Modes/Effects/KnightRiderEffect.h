#pragma once

#include "Modes/ModeEffect.h"

class KnightRiderEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        KnightRiderState &scanner = state.data.knightRider;
        const uint8_t fading = static_cast<uint8_t>(400u / (state.cols + 1u));
        for (uint8_t col = 0; col < state.cols; col++) {
            scanner.glow[col] = dimmed(scanner.glow[col], fading);
        }

        if (scanner.position == 0) {
            scanner.returning = false;
        } else if (scanner.position + 1 >= state.cols) {
            scanner.returning = true;
        }
        scanner.position += scanner.returning ? -1 : 1;
        if (scanner.position < state.cols) {
            scanner.glow[scanner.position] = 255;
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const uint8_t height = bandHeight(state);
        const uint8_t top = (state.rows - height) / 2;
        if (row < top || row >= top + height) {
            return HsbColor(0.f, 1.f, 0.f);
        }
        const float glow = state.data.knightRider.glow[col] / 255.f;
        return HsbColor(0.f, 1.f, settings.brightness * glow * glow);
    }

    static uint8_t bandHeight(const EffectState &state) {
        return state.rows < 10 ? 2 : state.rows / 5;
    }
};
