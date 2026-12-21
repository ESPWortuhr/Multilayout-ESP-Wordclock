#pragma once

#include "WordClockState.h"
#include <Arduino.h>
#include <NeoPixelBus.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

struct EffectSettings {
    float brightness;
    uint8_t fireCooling;
    uint8_t fireSparking;
};

struct EffectState {
    uint8_t rows = 0;
    uint8_t cols = 0;
    uint32_t frame = 0;
    uint8_t cell[MAX_ROW_SIZE][MAX_COL_SIZE];
    int8_t head[MAX_COL_SIZE];
    uint8_t pace[MAX_COL_SIZE];
    uint8_t wait[MAX_COL_SIZE];

    void reset(uint8_t newRows, uint8_t newCols) {
        rows = newRows > MAX_ROW_SIZE ? MAX_ROW_SIZE : newRows;
        cols = newCols > MAX_COL_SIZE ? MAX_COL_SIZE : newCols;
        frame = 0;
        memset(cell, 0, sizeof(cell));
        memset(head, 0, sizeof(head));
        memset(pace, 0, sizeof(pace));
        memset(wait, 0, sizeof(wait));
    }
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
