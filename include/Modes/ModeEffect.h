#pragma once

#include "Modes/EffectState.h"
#include <Arduino.h>
#include <NeoPixelBus.h>
#include <math.h>
#include <stdint.h>

struct EffectSettings {
    float brightness;
    uint8_t fireCooling;
    uint8_t fireSparking;
    uint16_t frameMillis;
};

class IModeEffect {
public:
    virtual ~IModeEffect() = default;

    virtual void begin(EffectState &state) { (void)state; }

    virtual void step(EffectState &state, const EffectSettings &settings) {
        (void)state;
        (void)settings;
    }

    virtual HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                           const EffectSettings &settings) const = 0;
};

inline void advancePhases(float *phase, const float *step, uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        phase[i] += step[i];
        phase[i] -= floorf(phase[i]);
    }
}

inline float unitPhase(float value) { return value - floorf(value); }

inline float clampUnit(float value) {
    if (value < 0.f) {
        return 0.f;
    }
    return value > 1.f ? 1.f : value;
}

inline float normalizedCol(const EffectState &state, uint8_t col) {
    return col * 11.f / (state.cols > 0 ? state.cols : 1);
}

inline float normalizedRow(const EffectState &state, uint8_t row) {
    return row * 10.f / (state.rows > 0 ? state.rows : 1);
}

inline uint8_t dimmed(uint8_t level, uint8_t amount) {
    return level > amount ? static_cast<uint8_t>(level - amount) : 0;
}

inline float ringGlow(float distance, float radius) {
    return clampUnit(1.f - fabsf(distance - radius));
}
