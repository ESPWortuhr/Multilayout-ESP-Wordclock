#pragma once

#include "Modes/ModeEffect.h"

class MatrixEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        for (uint8_t col = 0; col < state.cols; col++) {
            state.data.matrix.head[col] =
                static_cast<int8_t>(-random(0, state.rows + 1));
            state.data.matrix.pace[col] = static_cast<uint8_t>(random(1, 4));
            state.data.matrix.wait[col] = state.data.matrix.pace[col];
        }
    }

    void step(EffectState &state, const EffectSettings &) override {
        for (uint8_t row = 0; row < state.rows; row++) {
            for (uint8_t col = 0; col < state.cols; col++) {
                uint8_t &trail = state.data.matrix.trail[row][col];
                trail = trail <= 36 ? 0 : static_cast<uint8_t>(trail - 36);
            }
        }

        for (uint8_t col = 0; col < state.cols; col++) {
            if (state.data.matrix.wait[col] > 1) {
                state.data.matrix.wait[col]--;
                continue;
            }
            state.data.matrix.wait[col] = state.data.matrix.pace[col];
            state.data.matrix.head[col]++;

            if (state.data.matrix.head[col] >=
                static_cast<int16_t>(state.rows) + 2) {
                state.data.matrix.head[col] =
                    static_cast<int8_t>(-random(1, state.rows));
                state.data.matrix.pace[col] =
                    static_cast<uint8_t>(random(1, 4));
            } else if (state.data.matrix.head[col] >= 0 &&
                       state.data.matrix.head[col] < state.rows) {
                state.data.matrix.trail[state.data.matrix.head[col]][col] = 255;
            }
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        if (state.data.matrix.head[col] == row) {
            return HsbColor(0.33f, 0.25f, settings.brightness);
        }
        const float trail = state.data.matrix.trail[row][col] / 255.f;
        return HsbColor(0.33f, 1.f, settings.brightness * trail * trail);
    }
};
