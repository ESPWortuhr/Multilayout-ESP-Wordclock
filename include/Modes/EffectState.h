#pragma once

#include "WordClockState.h"
#include <stdint.h>
#include <string.h>

constexpr uint8_t MAX_STARS = 48;
constexpr uint8_t MAX_ROCKETS = 3;
constexpr uint8_t MAX_SNAKE_LENGTH = 40;
constexpr uint8_t MAX_BLIPS = 3;
constexpr uint8_t MAX_DROPS = 4;
constexpr uint8_t MAX_BLOBS = 4;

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

struct CandleState {
    float height;
    float sway;
    float targetHeight;
    float targetSway;
};

struct RadarBlip {
    uint8_t row;
    uint8_t col;
    uint8_t level;
};

struct RadarState {
    float beam;
    RadarBlip blips[MAX_BLIPS];
};

struct SpiralState {
    float phase[2];
};

struct WaterDrop {
    uint8_t row;
    uint8_t col;
    uint8_t age;
    bool falling;
};

struct WaterDropState {
    WaterDrop drops[MAX_DROPS];
};

struct OceanState {
    float phase[3];
    float surface[MAX_COL_SIZE];
};

struct LavaLampState {
    float phase[2 * MAX_BLOBS];
    float row[MAX_BLOBS];
    float col[MAX_BLOBS];
};

struct ThunderstormState {
    int8_t rain[MAX_COL_SIZE];
    uint8_t bolt[MAX_ROW_SIZE];
    uint8_t flash;
    uint8_t afterflashes;
    uint16_t pause;
};

struct KnightRiderState {
    uint8_t glow[MAX_COL_SIZE];
    uint8_t position;
    bool returning;
};

struct EcgState {
    uint8_t top[MAX_COL_SIZE];
    uint8_t bottom[MAX_COL_SIZE];
    uint8_t level[MAX_COL_SIZE];
    uint8_t head;
    uint8_t sample;
    uint8_t row;
};

union EffectData {
    FireState fire;
    MatrixState matrix;
    StarfieldState starfield;
    PlasmaState plasma;
    AuroraState aurora;
    FireworkState firework;
    SnakeState snake;
    CandleState candle;
    RadarState radar;
    SpiralState spiral;
    WaterDropState waterDrops;
    OceanState ocean;
    LavaLampState lavaLamp;
    ThunderstormState thunderstorm;
    KnightRiderState knightRider;
    EcgState ecg;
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
