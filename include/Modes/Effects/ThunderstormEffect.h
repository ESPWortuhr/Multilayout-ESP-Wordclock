#pragma once

#include "Modes/ModeEffect.h"

class ThunderstormEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        for (uint8_t col = 0; col < state.cols; col++) {
            state.data.thunderstorm.rain[col] = startOfRain(state);
        }
    }

    void step(EffectState &state, const EffectSettings &) override {
        ThunderstormState &storm = state.data.thunderstorm;
        for (uint8_t col = 0; col < state.cols; col++) {
            storm.rain[col]++;
            if (storm.rain[col] > state.rows) {
                storm.rain[col] = startOfRain(state);
            }
        }

        storm.flash = dimmed(storm.flash, 45);
        if (random(35) == 0) {
            strike(state);
        } else if (storm.flash > 0 && random(4) == 0) {
            storm.flash = 255;
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const ThunderstormState &storm = state.data.thunderstorm;
        const float flash = storm.flash / 255.f;
        if (storm.flash > 0 && storm.bolt[row] == col) {
            return HsbColor(0.62f, 0.1f, settings.brightness * flash);
        }

        const float sky = 0.3f * flash * flash;
        const float weather = row < cloudRows(state)       ? 0.15f
                              : storm.rain[col] == row     ? 0.5f
                              : storm.rain[col] == row + 1 ? 0.2f
                                                           : 0.f;
        if (sky > weather) {
            return HsbColor(0.65f, 0.35f, settings.brightness * sky);
        }
        return HsbColor(0.61f, row < cloudRows(state) ? 0.45f : 0.9f,
                        settings.brightness * weather);
    }

private:
    static uint8_t cloudRows(const EffectState &state) {
        return state.rows / 5;
    }

    static int8_t startOfRain(const EffectState &state) {
        return static_cast<int8_t>(cloudRows(state) - random(state.rows));
    }

    static void strike(EffectState &state) {
        ThunderstormState &storm = state.data.thunderstorm;
        int16_t col = static_cast<int16_t>(random(state.cols));
        for (uint8_t row = 0; row < state.rows; row++) {
            storm.bolt[row] = static_cast<uint8_t>(col);
            col += static_cast<int16_t>(random(-1, 2));
            if (col < 0) {
                col = 0;
            } else if (col >= state.cols) {
                col = state.cols - 1;
            }
        }
        storm.flash = 255;
    }
};
