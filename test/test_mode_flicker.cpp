#include "Modes/ModeEffects.h"

#include "support/check.h"
#include <math.h>
#include <stdlib.h>

GLOBAL G;

namespace {

constexpr float ANY = 1.f;
constexpr float VISIBLE = 0.1f;
constexpr uint16_t WARM_UP_FRAMES = 40;
constexpr uint16_t FRAMES = 1000;

struct FlickerLimits {
    uint8_t prog;
    const char *name;
    float step;
    float blink;
    float front;
    float hue;
};

const FlickerLimits LIMITS[] = {
    {COMMAND_MODE_RAINBOWCYCLE, "rainbow", 0.01f, 0.01f, 0.01f, 0.01f},
    {COMMAND_MODE_RAINBOW, "colour change", 0.01f, 0.01f, 0.01f, 0.01f},
    {COMMAND_MODE_FIRE, "fire", ANY, ANY, 0.3f, 0.2f},
    {COMMAND_MODE_PLASMA, "plasma", 0.01f, 0.01f, 0.01f, 0.07f},
    {COMMAND_MODE_STARFIELD, "starfield", 0.12f, 0.05f, 0.01f, 0.01f},
    {COMMAND_MODE_AURORA, "aurora", 0.14f, 0.07f, 0.01f, ANY},
    {COMMAND_MODE_MATRIX, "matrix", ANY, 0.35f, 0.12f, 0.01f},
    {COMMAND_MODE_FIREWORK, "firework", ANY, ANY, 0.15f, ANY},
    {COMMAND_MODE_SNAKE, "snake", ANY, 0.55f, 0.05f, ANY},
    {COMMAND_MODE_CANDLE, "candle", ANY, ANY, 0.06f, 0.05f},
    {COMMAND_MODE_RADAR, "radar", ANY, 0.2f, 0.06f, 0.01f},
    {COMMAND_MODE_SPIRAL, "spiral", 0.2f, 0.02f, 0.03f, 0.01f},
    {COMMAND_MODE_WATER_DROPS, "water drops", ANY, 0.85f, 0.16f, 0.1f},
    {COMMAND_MODE_OCEAN, "ocean", 0.65f, 0.6f, 0.04f, 0.06f},
    {COMMAND_MODE_LAVA_LAMP, "lava lamp", 0.75f, 0.45f, 0.06f, 0.07f},
    {COMMAND_MODE_THUNDERSTORM, "thunderstorm", ANY, 0.4f, 0.45f, 0.06f},
    {COMMAND_MODE_KNIGHT_RIDER, "knight rider", ANY, 0.4f, 0.03f, 0.01f},
    {COMMAND_MODE_ECG, "ecg", ANY, 0.3f, 0.1f, 0.01f}};

struct Flicker {
    float step = 0.f;
    float blink = 0.f;
    float front = 0.f;
    float hue = 0.f;
};

float hueDistance(float a, float b) {
    const float distance = fabsf(a - b);
    return distance > 0.5f ? 1.f - distance : distance;
}

Flicker measure(IModeEffect &effect, uint8_t rows, uint8_t cols) {
    const EffectSettings settings = {1.f, FIRE_COOLING_DEFAULT,
                                     FIRE_SPARKING_DEFAULT, 180};
    static HsbColor previous[MAX_ROW_SIZE][MAX_COL_SIZE];
    static float lastChange[MAX_ROW_SIZE][MAX_COL_SIZE];

    Flicker worst;
    EffectState state;
    state.reset(rows, cols);
    effect.begin(state);

    for (uint16_t frame = 0; frame < WARM_UP_FRAMES + FRAMES; frame++) {
        effect.step(state, settings);
        state.frame++;
        float sum = 0.f;

        for (uint8_t row = 0; row < state.rows; row++) {
            for (uint8_t col = 0; col < state.cols; col++) {
                const HsbColor now = effect.color(state, row, col, settings);
                const HsbColor was = previous[row][col];
                const float change = frame > 0 ? now.B - was.B : 0.f;
                const float changeBefore = lastChange[row][col];
                previous[row][col] = now;
                lastChange[row][col] = change;

                if (frame < WARM_UP_FRAMES) {
                    continue;
                }
                sum += change;
                worst.step = fmaxf(worst.step, fabsf(change));
                if (change * changeBefore < 0.f) {
                    worst.blink = fmaxf(
                        worst.blink, fminf(fabsf(change), fabsf(changeBefore)));
                }
                if (now.B > VISIBLE && was.B > VISIBLE && now.S > VISIBLE) {
                    worst.hue = fmaxf(worst.hue, hueDistance(now.H, was.H));
                }
            }
        }
        worst.front =
            fmaxf(worst.front, fabsf(sum) / (state.rows * state.cols));
    }
    return worst;
}

void checkLimit(const FlickerLimits &mode, const uint8_t (&geometry)[2],
                const char *what, float measured, float limit) {
    char message[128];
    snprintf(message, sizeof message, "%s on %ux%u: %s %.3f stays below %.3f",
             mode.name, geometry[0], geometry[1], what, measured, limit);
    check(measured <= limit, message);
}

void checkEveryEffectHasLimits() {
    for (uint16_t prog = 0; prog <= UINT8_MAX; prog++) {
        if (modeEffectFor(static_cast<uint8_t>(prog)) == nullptr) {
            continue;
        }
        bool found = false;
        for (const FlickerLimits &mode : LIMITS) {
            found = found || mode.prog == prog;
        }
        char message[64];
        snprintf(message, sizeof message, "mode %u has flicker limits", prog);
        check(found, message);
    }
}

void checkEffectsDoNotFlicker() {
    const uint8_t geometries[][2] = {
        {8, 8}, {10, 11}, {11, 11}, {16, 18}, {MAX_ROW_SIZE, MAX_COL_SIZE}};

    for (const FlickerLimits &mode : LIMITS) {
        for (const auto &geometry : geometries) {
            const Flicker worst =
                measure(*modeEffectFor(mode.prog), geometry[0], geometry[1]);
            checkLimit(mode, geometry, "brightness step", worst.step,
                       mode.step);
            checkLimit(mode, geometry, "single frame blink", worst.blink,
                       mode.blink);
            checkLimit(mode, geometry, "whole front step", worst.front,
                       mode.front);
            checkLimit(mode, geometry, "hue step", worst.hue, mode.hue);
        }
    }
}

} // namespace

int main() {
    checkEveryEffectHasLimits();
    checkEffectsDoNotFlicker();
    return report("mode flicker");
}
