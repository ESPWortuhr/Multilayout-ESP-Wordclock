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

constexpr uint8_t MAX_STARS = 48;
constexpr uint8_t MAX_ROCKETS = 3;
constexpr uint8_t MAX_SNAKE_LENGTH = 40;

struct FireState {
    uint8_t heat[MAX_ROW_SIZE][MAX_COL_SIZE];
};

struct MatrixState {
    uint8_t trail[MAX_ROW_SIZE][MAX_COL_SIZE];
    int8_t head[MAX_COL_SIZE];
    uint8_t pace[MAX_COL_SIZE];
    uint8_t wait[MAX_COL_SIZE];
};

struct Star {
    uint8_t row;
    uint8_t col;
    uint8_t level;
    uint8_t peak;
    uint8_t warmth;
    uint8_t speed;
    bool rising;
};

struct StarfieldState {
    Star stars[MAX_STARS];
};

struct PlasmaState {
    float phase[7];
    float diagonal;
    float radial;
    float hue;
    float offsetX;
    float offsetY;
    float colWave[MAX_COL_SIZE];
    float rowWave[MAX_ROW_SIZE];
};

struct AuroraState {
    float phase[5];
    float curtain[MAX_COL_SIZE];
    float shimmer[MAX_COL_SIZE];
    float hueBase[MAX_COL_SIZE];
};

enum RocketStage : uint8_t { ROCKET_IDLE, ROCKET_RISING, ROCKET_BURSTING };

struct Rocket {
    RocketStage stage;
    uint8_t row;
    uint8_t col;
    uint8_t apex;
    uint8_t hue;
    uint8_t age;
    float radius;
    float fade;
};

struct FireworkState {
    Rocket rockets[MAX_ROCKETS];
};

struct GridCell {
    uint8_t row;
    uint8_t col;

    bool operator==(const GridCell &other) const {
        return row == other.row && col == other.col;
    }
};

struct SnakeState {
    GridCell body[MAX_SNAKE_LENGTH];
    GridCell food;
    uint8_t length;
    uint8_t growth;
    uint8_t ending;
};

union EffectData {
    FireState fire;
    MatrixState matrix;
    StarfieldState starfield;
    PlasmaState plasma;
    AuroraState aurora;
    FireworkState firework;
    SnakeState snake;
};

struct EffectState {
    uint8_t prog = COMMAND_IDLE;
    uint8_t rows = 0;
    uint8_t cols = 0;
    uint32_t frame = 0;
    EffectData data;

    void reset(uint8_t newRows, uint8_t newCols) {
        rows = clampedRows(newRows);
        cols = clampedCols(newCols);
        frame = 0;
        memset(&data, 0, sizeof(data));
    }

    bool select(uint8_t newProg, uint8_t newRows, uint8_t newCols) {
        if (newProg == prog && clampedRows(newRows) == rows &&
            clampedCols(newCols) == cols) {
            return false;
        }
        reset(newRows, newCols);
        prog = newProg;
        return true;
    }

    void release() { prog = COMMAND_IDLE; }

private:
    static uint8_t clampedRows(uint8_t value) {
        return value > MAX_ROW_SIZE ? MAX_ROW_SIZE : value;
    }

    static uint8_t clampedCols(uint8_t value) {
        return value > MAX_COL_SIZE ? MAX_COL_SIZE : value;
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
