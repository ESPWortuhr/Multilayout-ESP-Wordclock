#pragma once

#include "Modes/ModeEffect.h"

class FireEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &settings) override {
        const uint8_t rows = state.rows;
        if (rows == 0 || state.cols == 0) {
            return;
        }

        const uint8_t cooling =
            static_cast<uint8_t>((settings.fireCooling * 10u) / rows) + 2u;
        const uint8_t sparkRows = rows < SPARK_ROWS ? rows : SPARK_ROWS;

        for (uint8_t col = 0; col < state.cols; col++) {
            for (uint8_t cell = 0; cell < rows; cell++) {
                state.data.fire.heat[cell][col] =
                    cool(state.data.fire.heat[cell][col], random(cooling));
            }

            for (uint8_t cell = rows - 1; cell >= 2; cell--) {
                const uint16_t below = state.data.fire.heat[cell - 1][col] +
                                       2u * state.data.fire.heat[cell - 2][col];
                state.data.fire.heat[cell][col] =
                    static_cast<uint8_t>(below / 3u);
            }

            if (random(256) < settings.fireSparking) {
                const uint8_t cell = static_cast<uint8_t>(random(sparkRows));
                state.data.fire.heat[cell][col] =
                    ignite(state.data.fire.heat[cell][col], random(160, 256));
            }
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const uint8_t heat = state.data.fire.heat[state.rows - 1 - row][col];
        const float yellow = 60.f / 360.f;
        const float brightness = settings.brightness;

        if (heat < 85) {
            return HsbColor(0.f, 1.f, brightness * heat / 85.f);
        }
        if (heat < 170) {
            return HsbColor(yellow * (heat - 85) / 85.f, 1.f, brightness);
        }
        return HsbColor(yellow, 1.f - (heat - 170) / 85.f, brightness);
    }

private:
    enum : uint8_t { SPARK_ROWS = 3 };

    static uint8_t cool(uint8_t heat, uint8_t amount) {
        return heat > amount ? static_cast<uint8_t>(heat - amount) : 0;
    }

    static uint8_t ignite(uint8_t heat, uint8_t amount) {
        const uint16_t sum = static_cast<uint16_t>(heat) + amount;
        return sum > 255 ? 255 : static_cast<uint8_t>(sum);
    }
};
