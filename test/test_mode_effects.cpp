#include "Modes/ModeEffects.h"

#include "support/check.h"

GLOBAL G;

namespace {

struct NamedMode {
    uint8_t prog;
    const char *name;
};

const NamedMode MODES[] = {{COMMAND_MODE_RAINBOWCYCLE, "rainbow"},
                           {COMMAND_MODE_RAINBOW, "colour change"},
                           {COMMAND_MODE_FIRE, "fire"},
                           {COMMAND_MODE_PLASMA, "plasma"},
                           {COMMAND_MODE_STARFIELD, "starfield"},
                           {COMMAND_MODE_AURORA, "aurora"},
                           {COMMAND_MODE_MATRIX, "matrix"}};

EffectSettings settingsAt(float brightness) {
    return EffectSettings{brightness, FIRE_COOLING_DEFAULT,
                          FIRE_SPARKING_DEFAULT};
}

void start(IModeEffect &effect, EffectState &state, uint8_t rows,
           uint8_t cols) {
    state.reset(rows, cols);
    effect.begin(state);
}

void advance(IModeEffect &effect, EffectState &state, float brightness) {
    effect.step(state, settingsAt(brightness));
    state.frame++;
}

bool inUnitRange(float value) { return value >= 0.f && value <= 1.f; }

void checkEveryEffectModeHasAnEffect() {
    char message[64];
    for (const NamedMode &mode : MODES) {
        snprintf(message, sizeof message, "%s has a mode effect", mode.name);
        check(modeEffectFor(mode.prog) != nullptr, message);
    }
    check(modeEffectFor(COMMAND_MODE_WORD_CLOCK) == nullptr,
          "the word clock is not a mode effect");
    check(modeEffectFor(COMMAND_MODE_SCROLLINGTEXT) == nullptr,
          "the scrolling text is not a mode effect");
}

void checkColorsStayInRange() {
    const uint8_t geometries[][2] = {
        {8, 8}, {10, 11}, {11, 11}, {16, 18}, {MAX_ROW_SIZE, MAX_COL_SIZE}};
    char message[96];

    for (const NamedMode &mode : MODES) {
        IModeEffect &effect = *modeEffectFor(mode.prog);
        for (const auto &geometry : geometries) {
            EffectState state;
            start(effect, state, geometry[0], geometry[1]);
            bool ok = true;

            for (uint16_t frame = 0; frame < 600; frame++) {
                advance(effect, state, 0.8f);
                for (uint8_t row = 0; row < state.rows; row++) {
                    for (uint8_t col = 0; col < state.cols; col++) {
                        const HsbColor c =
                            effect.color(state, row, col, settingsAt(0.8f));
                        ok = ok && inUnitRange(c.H) && inUnitRange(c.S) &&
                             c.B >= 0.f && c.B <= 0.8f + 1e-5f;
                    }
                }
            }

            snprintf(message, sizeof message,
                     "%s on %ux%u keeps hue, saturation and brightness in "
                     "range",
                     mode.name, geometry[0], geometry[1]);
            check(ok, message);
        }
    }
}

void checkZeroBrightnessIsDark() {
    char message[64];
    for (const NamedMode &mode : MODES) {
        IModeEffect &effect = *modeEffectFor(mode.prog);
        EffectState state;
        start(effect, state, 10, 11);
        bool dark = true;
        for (uint16_t frame = 0; frame < 100; frame++) {
            advance(effect, state, 0.f);
            for (uint8_t row = 0; row < state.rows; row++) {
                for (uint8_t col = 0; col < state.cols; col++) {
                    dark =
                        dark &&
                        effect.color(state, row, col, settingsAt(0.f)).B == 0.f;
                }
            }
        }
        snprintf(message, sizeof message, "%s is dark at brightness 0",
                 mode.name);
        check(dark, message);
    }
}

void checkEffectsMove() {
    char message[64];
    for (const NamedMode &mode : MODES) {
        IModeEffect &effect = *modeEffectFor(mode.prog);
        EffectState state;
        start(effect, state, 10, 11);
        HsbColor before[10][11];
        for (uint16_t frame = 0; frame < 40; frame++) {
            advance(effect, state, 1.f);
        }
        for (uint8_t row = 0; row < 10; row++) {
            for (uint8_t col = 0; col < 11; col++) {
                before[row][col] =
                    effect.color(state, row, col, settingsAt(1.f));
            }
        }
        for (uint16_t frame = 0; frame < 20; frame++) {
            advance(effect, state, 1.f);
        }
        uint16_t changed = 0;
        float lit = 0.f;
        for (uint8_t row = 0; row < 10; row++) {
            for (uint8_t col = 0; col < 11; col++) {
                const HsbColor now =
                    effect.color(state, row, col, settingsAt(1.f));
                const HsbColor &was = before[row][col];
                changed += (now.H != was.H || now.S != was.S || now.B != was.B)
                               ? 1
                               : 0;
                lit += now.B;
            }
        }
        snprintf(message, sizeof message, "%s changes over time", mode.name);
        check(changed > 5, message);
        snprintf(message, sizeof message, "%s lights the front", mode.name);
        check(lit > 2.f, message);
    }
}

void checkOversizedGeometryIsClamped() {
    EffectState state;
    state.reset(200, 200);
    check(state.rows == MAX_ROW_SIZE && state.cols == MAX_COL_SIZE,
          "a geometry beyond the buffers is clamped to them");
}

} // namespace

int main() {
    checkEveryEffectModeHasAnEffect();
    checkColorsStayInRange();
    checkZeroBrightnessIsDark();
    checkEffectsMove();
    checkOversizedGeometryIsClamped();
    return report("mode effects");
}
