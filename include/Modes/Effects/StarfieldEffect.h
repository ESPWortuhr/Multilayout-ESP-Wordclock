#pragma once

#include "Modes/ModeEffect.h"

class StarfieldEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        for (uint8_t row = 0; row < state.rows; row++) {
            for (uint8_t col = 0; col < state.cols; col++) {
                uint8_t &star = state.cell[row][col];
                if (star == 0) {
                    continue;
                }
                if (star & 1U) {
                    star = star >= 239 ? 254 : static_cast<uint8_t>(star + 16);
                } else {
                    star = star <= 6 ? 0 : static_cast<uint8_t>(star - 6);
                }
            }
        }

        if (state.rows > 0 && state.cols > 0 && random(100) < 35) {
            const uint8_t row = static_cast<uint8_t>(random(state.rows));
            const uint8_t col = static_cast<uint8_t>(random(state.cols));
            if (state.cell[row][col] == 0) {
                state.cell[row][col] = 1;
            }
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const float star = (state.cell[row][col] & 0xFEU) / 254.f;
        const float sky =
            0.04f + 0.03f * row / (state.rows > 0 ? state.rows : 1);
        const float hue = ((row * 7U + col * 13U) % 3U == 0) ? 0.12f : 0.6f;

        return HsbColor(hue, 0.9f - 0.75f * star,
                        settings.brightness * (star > sky ? star : sky));
    }
};
