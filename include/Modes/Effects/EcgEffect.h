#pragma once

#include "Modes/ModeEffect.h"

class EcgEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        state.data.ecg.row = rowFor(state, 0);
    }

    void step(EffectState &state, const EffectSettings &) override {
        if (state.cols == 0) {
            return;
        }
        EcgState &ecg = state.data.ecg;
        const uint8_t fading = static_cast<uint8_t>(230u / state.cols);
        for (uint8_t col = 0; col < state.cols; col++) {
            ecg.level[col] = dimmed(ecg.level[col], fading);
        }

        const uint8_t next = rowFor(state, ecg.sample);
        ecg.top[ecg.head] = next < ecg.row ? next : ecg.row;
        ecg.bottom[ecg.head] = next > ecg.row ? next : ecg.row;
        ecg.level[ecg.head] = 255;
        ecg.row = next;
        ecg.head = (ecg.head + 1) % state.cols;
        ecg.sample = (ecg.sample + 1) % SAMPLES;
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const EcgState &ecg = state.data.ecg;
        if (row < ecg.top[col] || row > ecg.bottom[col]) {
            return HsbColor(1.f / 3.f, 1.f, 0.f);
        }
        const float level = ecg.level[col] / 255.f;
        return HsbColor(1.f / 3.f, ecg.level[col] == 255 ? 0.4f : 1.f,
                        settings.brightness * level * level);
    }

private:
    enum : uint8_t { SAMPLES = 13 };

    static uint8_t rowFor(const EffectState &state, uint8_t sample) {
        static const int8_t HEARTBEAT[SAMPLES] = {0,   0, 0, 20, 0, -15, 100,
                                                  -45, 0, 0, 30, 0, 0};
        const float row =
            state.rows * (0.62f - 0.55f * HEARTBEAT[sample] / 100.f);
        const float lowest = state.rows - 1.f;
        return static_cast<uint8_t>(row > lowest ? lowest : row);
    }
};
