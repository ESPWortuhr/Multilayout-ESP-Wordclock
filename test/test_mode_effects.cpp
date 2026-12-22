#include "Modes/ModeEffects.h"

#include "support/check.h"
#include <math.h>
#include <stdlib.h>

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
                           {COMMAND_MODE_MATRIX, "matrix"},
                           {COMMAND_MODE_FIREWORK, "firework"},
                           {COMMAND_MODE_SNAKE, "snake"},
                           {COMMAND_MODE_CANDLE, "candle"},
                           {COMMAND_MODE_RADAR, "radar"},
                           {COMMAND_MODE_SPIRAL, "spiral"},
                           {COMMAND_MODE_WATER_DROPS, "water drops"},
                           {COMMAND_MODE_OCEAN, "ocean"},
                           {COMMAND_MODE_LAVA_LAMP, "lava lamp"},
                           {COMMAND_MODE_THUNDERSTORM, "thunderstorm"},
                           {COMMAND_MODE_KNIGHT_RIDER, "knight rider"},
                           {COMMAND_MODE_ECG, "ecg"}};

EffectSettings settingsAt(float brightness, uint16_t frameMillis = 180) {
    return EffectSettings{brightness, FIRE_COOLING_DEFAULT,
                          FIRE_SPARKING_DEFAULT, frameMillis};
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
        for (uint16_t frame = 0; frame < 13; frame++) {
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

HsbColor colorTemperature(uint16_t kelvin, float brightness) {
    const float t = kelvin / 100.f;
    float red = 255.f;
    float green;
    float blue;

    if (t <= 66.f) {
        green = 99.4708025861f * logf(t) - 161.1195681661f;
    } else {
        red = 329.698727446f * powf(t - 60.f, -0.1332047592f);
        green = 288.1221695283f * powf(t - 60.f, -0.0755148492f);
    }

    if (t >= 66.f) {
        blue = 255.f;
    } else if (t <= 19.f) {
        blue = 0.f;
    } else {
        blue = 138.5177312231f * logf(t - 10.f) - 305.0447927307f;
    }

    const float r = fminf(fmaxf(red, 0.f), 255.f) / 255.f;
    const float g = fminf(fmaxf(green, 0.f), 255.f) / 255.f;
    const float b = fminf(fmaxf(blue, 0.f), 255.f) / 255.f;
    const float maximum = fmaxf(r, fmaxf(g, b));
    const float delta = maximum - fminf(r, fminf(g, b));

    float hue = 0.f;
    if (delta > 0.f) {
        if (maximum == r) {
            hue = (g - b) / delta;
        } else if (maximum == g) {
            hue = (b - r) / delta + 2.f;
        } else {
            hue = (r - g) / delta + 4.f;
        }
        hue = hue < 0.f ? hue / 6.f + 1.f : hue / 6.f;
    }

    return HsbColor(hue, maximum > 0.f ? delta / maximum : 0.f, brightness);
}

void checkColorTemperature() {
    const HsbColor warm = colorTemperature(2700, 1.f);
    const HsbColor daylight = colorTemperature(6500, 1.f);
    check(warm.H > 0.05f && warm.H < 0.12f, "2700 K is a warm orange white");
    check(warm.S > 0.4f && warm.S < 0.8f, "2700 K is clearly tinted");
    check(daylight.S < 0.05f, "6500 K is close to neutral white");

    bool matches = true;
    for (uint16_t warmth = 0; warmth <= 255; warmth++) {
        const uint16_t kelvin = static_cast<uint16_t>(
            StarfieldEffect::WARM_KELVIN +
            (StarfieldEffect::COOL_KELVIN - StarfieldEffect::WARM_KELVIN) *
                warmth / 255u);
        const HsbColor exact = colorTemperature(kelvin, 1.f);
        const HsbColor table =
            StarfieldEffect::white(static_cast<uint8_t>(warmth), 1.f);
        matches = matches && fabsf(table.S - exact.S) < 0.02f &&
                  (exact.S < 0.05f || fabsf(table.H - exact.H) < 0.02f);
    }
    check(matches, "the white table follows the colour temperature curve");
}

void checkStarfieldLooksLikeStars() {
    const HsbColor warmest = StarfieldEffect::white(0, 1.f);
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    char message[96];

    for (const auto &geometry : geometries) {
        StarfieldEffect effect;
        EffectState state;
        start(effect, state, geometry[0], geometry[1]);

        bool white = true;
        bool belowMax = true;
        uint32_t litCells = 0;
        uint32_t samples = 0;
        float dimmest = 1.f;
        float brightest = 0.f;

        for (uint16_t frame = 0; frame < 2000; frame++) {
            advance(effect, state, 0.6f);
            if (frame < 300) {
                continue;
            }
            for (uint8_t row = 0; row < state.rows; row++) {
                for (uint8_t col = 0; col < state.cols; col++) {
                    const HsbColor c =
                        effect.color(state, row, col, settingsAt(0.6f));
                    samples++;
                    if (c.B <= 0.f) {
                        continue;
                    }
                    litCells++;
                    white = white && c.S <= warmest.S + 1e-3f &&
                            (c.S < 0.05f || (c.H > 0.03f && c.H < 0.14f));
                    belowMax = belowMax && c.B <= 0.6f + 1e-5f;
                    dimmest = c.B < dimmest ? c.B : dimmest;
                    brightest = c.B > brightest ? c.B : brightest;
                }
            }
        }

        const float litShare = static_cast<float>(litCells) / samples;
        snprintf(message, sizeof message,
                 "starfield %ux%u: every star is a white between %u and %u K",
                 geometry[0], geometry[1], StarfieldEffect::WARM_KELVIN,
                 StarfieldEffect::COOL_KELVIN);
        check(white, message);
        snprintf(message, sizeof message,
                 "starfield %ux%u: no star exceeds the set brightness",
                 geometry[0], geometry[1]);
        check(belowMax, message);
        snprintf(message, sizeof message,
                 "starfield %ux%u: star brightness spreads from dim to bright",
                 geometry[0], geometry[1]);
        check(dimmest < 0.05f && brightest > 0.45f, message);
        snprintf(message, sizeof message,
                 "starfield %ux%u: about a tenth of the front is lit (%.3f)",
                 geometry[0], geometry[1], litShare);
        check(litShare > 0.05f && litShare < 0.15f, message);
    }
}

float referencePlasmaHue(const EffectState &state, uint32_t frame, uint8_t row,
                         uint8_t col) {
    const float t = frame * 0.08f;
    const float x = normalizedCol(state, col);
    const float y = normalizedRow(state, row);
    const float dx = x - 5.5f + 3.f * sinf(t * 0.37f);
    const float dy = y - 5.f + 3.f * cosf(t * 0.29f);
    const float value = sinf(x * 0.55f + t) + sinf(y * 0.45f - t * 1.3f) +
                        sinf((x + y) * 0.32f + t * 0.7f) +
                        sinf(sqrtf(dx * dx + dy * dy) * 0.7f - t * 1.1f);
    return unitPhase(value / 8.f + t * 0.02f);
}

HsbColor referenceAurora(const EffectState &state, uint32_t frame, uint8_t row,
                         uint8_t col, float &distanceToCurtain) {
    const float t = frame * 0.048f;
    const float rows = state.rows;
    const float x = normalizedCol(state, col);
    const float curtain = rows * (0.3f + 0.12f * sinf(x * 0.5f + t) +
                                  0.06f * sinf(x * 1.3f - t * 1.7f));
    const float distance = row - curtain;
    distanceToCurtain = distance;
    const float glow = distance < 0.f ? expf(distance * 9.f / rows)
                                      : expf(-distance / (rows * 0.45f));
    const float shimmer =
        0.55f + 0.45f * sinf(x * 0.9f + t * 2.3f) * sinf(x * 0.31f - t * 0.8f);
    const float hue = distance < 0.f
                          ? 0.8f
                          : 0.36f + 0.1f * sinf(x * 0.25f + t * 0.4f) +
                                0.08f * distance / rows;
    return HsbColor(unitPhase(hue), 1.f, clampUnit(glow * clampUnit(shimmer)));
}

float hueDistance(float a, float b) {
    const float d = fabsf(a - b);
    return d > 0.5f ? 1.f - d : d;
}

void checkSineTable() {
    float worst = 0.f;
    for (int i = -4000; i <= 4000; i++) {
        const float turns = i * 0.00137f;
        const float error = fabsf(sinTurns(turns) - sinf(turns * 6.2831853f));
        worst = error > worst ? error : worst;
    }
    check(worst < 2e-4f, "the sine table stays within 0.0002 of sinf");
    check(fabsf(cosTurns(0.f) - 1.f) < 1e-4f, "cosTurns(0) is 1");
}

void checkPrecomputedEffectsLookAsBefore() {
    const uint8_t geometries[][2] = {{10, 11}, {22, 18}};
    PlasmaEffect plasma;
    AuroraEffect aurora;
    bool plasmaSame = true;
    bool auroraSame = true;

    for (const auto &geometry : geometries) {
        EffectState plasmaState;
        EffectState auroraState;
        start(plasma, plasmaState, geometry[0], geometry[1]);
        start(aurora, auroraState, geometry[0], geometry[1]);

        for (uint32_t frame = 0; frame < 2000; frame++) {
            plasma.step(plasmaState, settingsAt(1.f));
            aurora.step(auroraState, settingsAt(1.f));
            for (uint8_t row = 0; row < geometry[0]; row++) {
                for (uint8_t col = 0; col < geometry[1]; col++) {
                    const HsbColor p =
                        plasma.color(plasmaState, row, col, settingsAt(1.f));
                    plasmaSame =
                        plasmaSame &&
                        hueDistance(p.H, referencePlasmaHue(plasmaState, frame,
                                                            row, col)) < 2e-3f;

                    const HsbColor a =
                        aurora.color(auroraState, row, col, settingsAt(1.f));
                    float distance;
                    const HsbColor r =
                        referenceAurora(auroraState, frame, row, col, distance);
                    const bool onCurtainEdge = fabsf(distance) < 0.01f;
                    auroraSame = auroraSame &&
                                 (r.B < 0.02f || onCurtainEdge ||
                                  hueDistance(a.H, r.H) < 2e-3f) &&
                                 fabsf(a.B - r.B) < 3e-3f;
                }
            }
        }
    }

    check(plasmaSame, "plasma looks as it did with sinf per pixel");
    check(auroraSame, "aurora looks as it did with sinf per pixel");
}

void checkLongRunsKeepPhasesBounded() {
    PlasmaEffect plasma;
    AuroraEffect aurora;
    EffectState plasmaState;
    EffectState auroraState;
    start(plasma, plasmaState, 10, 11);
    start(aurora, auroraState, 10, 11);

    for (uint32_t frame = 0; frame < 3000000; frame++) {
        plasma.step(plasmaState, settingsAt(1.f));
        aurora.step(auroraState, settingsAt(1.f));
    }

    bool bounded = true;
    for (float phase : plasmaState.data.plasma.phase) {
        bounded = bounded && phase >= 0.f && phase < 1.f;
    }
    for (float phase : auroraState.data.aurora.phase) {
        bounded = bounded && phase >= 0.f && phase < 1.f;
    }
    check(bounded, "after three million frames every phase is still a turn");

    const HsbColor before = plasma.color(plasmaState, 4, 5, settingsAt(1.f));
    plasma.step(plasmaState, settingsAt(1.f));
    const HsbColor after = plasma.color(plasmaState, 4, 5, settingsAt(1.f));
    const float change = hueDistance(before.H, after.H);
    check(change > 0.f && change < 0.05f,
          "after three million frames plasma still moves smoothly");
}

void checkSelectRestartsOnlyOnChange() {
    EffectState state;
    check(state.select(COMMAND_MODE_FIRE, 10, 11),
          "selecting the first effect starts it");
    state.frame = 42;
    check(!state.select(COMMAND_MODE_FIRE, 10, 11) && state.frame == 42,
          "selecting the running effect again keeps it going");
    check(state.select(COMMAND_MODE_PLASMA, 10, 11) && state.frame == 0,
          "selecting another effect restarts");
    state.frame = 7;
    check(state.select(COMMAND_MODE_PLASMA, 11, 11) && state.frame == 0,
          "a new front size restarts the effect");
    check(!state.select(COMMAND_MODE_PLASMA, 11, 11),
          "the same front size does not");
    check(state.select(COMMAND_MODE_PLASMA, 200, 200) &&
              state.rows == MAX_ROW_SIZE && state.cols == MAX_COL_SIZE,
          "an oversized front is clamped to the buffers");
    check(!state.select(COMMAND_MODE_PLASMA, 201, 199),
          "two oversized fronts clamp to the same geometry");
    state.release();
    check(state.select(COMMAND_MODE_PLASMA, 200, 200),
          "coming back from another mode restarts the effect");
}

float rowBrightness(IModeEffect &effect, const EffectState &state,
                    uint8_t row) {
    float sum = 0.f;
    for (uint8_t col = 0; col < state.cols; col++) {
        sum += effect.color(state, row, col, settingsAt(1.f)).B;
    }
    return sum;
}

void checkFireBurnsFromTheBottom() {
    FireEffect fire;
    EffectState state;
    state.select(COMMAND_MODE_FIRE, 10, 11);
    fire.begin(state);

    float bottom = 0.f;
    float top = 0.f;
    for (uint16_t frame = 0; frame < 500; frame++) {
        advance(fire, state, 1.f);
        bottom += rowBrightness(fire, state, state.rows - 1);
        top += rowBrightness(fire, state, 0);
    }

    check(bottom > 0.f, "the fire burns");
    check(bottom > 4.f * top, "the fire is hottest at the bottom row");
}

bool upperHalfIsDark(IModeEffect &effect, const EffectState &state) {
    for (uint8_t row = 0; row < state.rows / 2; row++) {
        if (rowBrightness(effect, state, row) > 0.f) {
            return false;
        }
    }
    return true;
}

void checkSwitchingLeavesNothingBehind() {
    StarfieldEffect starfield;
    FireEffect fire;
    EffectState state;
    state.select(COMMAND_MODE_STARFIELD, 10, 11);
    starfield.begin(state);
    for (uint16_t frame = 0; frame < 300; frame++) {
        advance(starfield, state, 1.f);
    }

    EffectState stale = state;
    advance(fire, stale, 1.f);
    check(!upperHalfIsDark(fire, stale),
          "stars read as heat would light the upper rows of the fire");

    check(state.select(COMMAND_MODE_FIRE, 10, 11),
          "switching from the starfield to the fire restarts");
    fire.begin(state);
    advance(fire, state, 1.f);
    check(upperHalfIsDark(fire, state),
          "the first fire frame after the starfield shows no stars");
}

void checkFireworkRisesAndFillsTheSky() {
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    char message[96];

    for (const auto &geometry : geometries) {
        FireworkShowEffect firework;
        EffectState state;
        start(firework, state, geometry[0], geometry[1]);

        advance(firework, state, 1.f);
        const float bottom = rowBrightness(firework, state, state.rows - 1);
        snprintf(message, sizeof message,
                 "the first rocket starts at the bottom of %ux%u", geometry[0],
                 geometry[1]);
        check(bottom > 0.f && upperHalfIsDark(firework, state), message);

        bool reached[MAX_ROW_SIZE][MAX_COL_SIZE] = {};
        uint16_t brightFrames = 0;
        uint16_t darkFrames = 0;
        for (uint16_t frame = 0; frame < 20000; frame++) {
            advance(firework, state, 1.f);
            float lit = 0.f;
            for (uint8_t row = 0; row < state.rows; row++) {
                for (uint8_t col = 0; col < state.cols; col++) {
                    const float b =
                        firework.color(state, row, col, settingsAt(1.f)).B;
                    reached[row][col] = reached[row][col] || b > 0.3f;
                    lit += b;
                }
            }
            darkFrames += lit == 0.f ? 1 : 0;
            brightFrames += lit > 8.f ? 1 : 0;
        }

        bool everywhere = true;
        for (uint8_t row = 0; row < state.rows; row++) {
            for (uint8_t col = 0; col < state.cols; col++) {
                everywhere = everywhere && reached[row][col];
            }
        }
        snprintf(message, sizeof message, "fireworks reach all of %ux%u",
                 geometry[0], geometry[1]);
        check(everywhere, message);
        snprintf(message, sizeof message, "the sky over %ux%u is never empty",
                 geometry[0], geometry[1]);
        check(darkFrames == 0, message);
        snprintf(message, sizeof message, "shells burst over %ux%u",
                 geometry[0], geometry[1]);
        check(brightFrames > 1000, message);
    }
}

bool snakeIsIntact(const EffectState &state) {
    const SnakeState &snake = state.data.snake;
    for (uint8_t i = 0; i < snake.length; i++) {
        const GridCell &cell = snake.body[i];
        if (cell.row >= state.rows || cell.col >= state.cols ||
            cell == snake.food) {
            return false;
        }
        for (uint8_t j = 0; j < i; j++) {
            if (snake.body[j] == cell) {
                return false;
            }
        }
        if (i > 0 && abs(cell.row - snake.body[i - 1].row) +
                             abs(cell.col - snake.body[i - 1].col) !=
                         1) {
            return false;
        }
    }
    return snake.food.row < state.rows && snake.food.col < state.cols;
}

void checkSnakePlaysByTheRules() {
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    char message[96];

    for (const auto &geometry : geometries) {
        SnakeGameEffect effect;
        EffectState state;
        start(effect, state, geometry[0], geometry[1]);
        const SnakeState &snake = state.data.snake;

        bool intact = snakeIsIntact(state);
        uint16_t meals = 0;
        uint16_t games = 0;
        uint32_t lengths = 0;
        uint8_t longest = 0;
        GridCell food = snake.food;

        for (uint32_t frame = 0; frame < 50000; frame++) {
            const bool ending = snake.ending > 0;
            advance(effect, state, 1.f);
            intact = intact && snakeIsIntact(state);
            if (ending && snake.ending == 0) {
                games++;
            } else if (!(snake.food == food)) {
                meals++;
            }
            if (!ending && snake.ending > 0) {
                lengths += snake.length;
            }
            food = snake.food;
            longest = snake.length > longest ? snake.length : longest;
        }

        snprintf(message, sizeof message,
                 "the snake on %ux%u stays whole and on the front", geometry[0],
                 geometry[1]);
        check(intact, message);
        snprintf(message, sizeof message, "the snake on %ux%u finds food",
                 geometry[0], geometry[1]);
        check(meals > 500, message);
        snprintf(message, sizeof message, "the game on %ux%u starts over",
                 geometry[0], geometry[1]);
        check(games > 2, message);
        snprintf(message, sizeof message, "the snake on %ux%u grows long",
                 geometry[0], geometry[1]);
        check(games > 0 && lengths / games >= 15, message);
        check(longest <= SnakeGameEffect::longest(state),
              "the snake stays within its buffer");
    }
}

void checkAngles() {
    float worst = 0.f;
    for (int16_t row = -22; row <= 22; row++) {
        for (int16_t col = -22; col <= 22; col++) {
            if (row == 0 && col == 0) {
                continue;
            }
            const float exact = atan2f(row, col) / (2.f * 3.14159265f);
            worst = fmaxf(
                worst, hueDistance(turnsTowards(row, col), wrapTurns(exact)));
        }
    }
    check(worst < 5e-4f, "the angle approximation follows atan2f");
    check(turnsTowards(0.f, 0.f) == 0.f, "the centre has a defined angle");
}

struct Coverage {
    bool everyCellLit = true;
    bool everyCellDark = true;
};

Coverage coverageOf(uint8_t prog, uint8_t rows, uint8_t cols, uint32_t frames) {
    bool lit[MAX_ROW_SIZE][MAX_COL_SIZE] = {};
    bool dark[MAX_ROW_SIZE][MAX_COL_SIZE] = {};
    IModeEffect &effect = *modeEffectFor(prog);
    EffectState state;
    start(effect, state, rows, cols);

    for (uint32_t frame = 0; frame < frames; frame++) {
        advance(effect, state, 1.f);
        for (uint8_t row = 0; row < rows; row++) {
            for (uint8_t col = 0; col < cols; col++) {
                const float b =
                    effect.color(state, row, col, settingsAt(1.f)).B;
                lit[row][col] = lit[row][col] || b > 0.6f;
                dark[row][col] = dark[row][col] || b < 0.25f;
            }
        }
    }

    Coverage coverage;
    for (uint8_t row = 0; row < rows; row++) {
        for (uint8_t col = 0; col < cols; col++) {
            coverage.everyCellLit = coverage.everyCellLit && lit[row][col];
            coverage.everyCellDark = coverage.everyCellDark && dark[row][col];
        }
    }
    return coverage;
}

void checkSweepingEffectsCoverTheFront() {
    const NamedMode sweeping[] = {{COMMAND_MODE_RADAR, "radar"},
                                  {COMMAND_MODE_SPIRAL, "spiral"},
                                  {COMMAND_MODE_WATER_DROPS, "water drops"}};
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    char message[96];

    for (const NamedMode &mode : sweeping) {
        for (const auto &geometry : geometries) {
            const Coverage coverage =
                coverageOf(mode.prog, geometry[0], geometry[1], 5000);
            snprintf(message, sizeof message, "%s light every cell of %ux%u",
                     mode.name, geometry[0], geometry[1]);
            check(coverage.everyCellLit, message);
            snprintf(message, sizeof message, "%s darken every cell of %ux%u",
                     mode.name, geometry[0], geometry[1]);
            check(coverage.everyCellDark, message);
        }
    }
}

void checkRadarTurnsClockwise() {
    RadarEffect radar;
    EffectState state;
    start(radar, state, 11, 11);
    advance(radar, state, 1.f);
    bool clockwise = true;
    const uint8_t rim[][2] = {{10, 5}, {5, 0}, {0, 5}, {5, 10}};
    for (const auto &cell : rim) {
        for (uint8_t frame = 0; frame < 10; frame++) {
            advance(radar, state, 1.f);
        }
        clockwise =
            clockwise &&
            radar.color(state, cell[0], cell[1], settingsAt(1.f)).B > 0.8f;
    }
    check(clockwise, "the radar beam turns clockwise once in 40 frames");
}

void checkCandleStandsUpright() {
    CandleEffect candle;
    EffectState state;
    start(candle, state, 10, 11);
    bool flameAboveWax = true;
    bool warm = true;
    for (uint16_t frame = 0; frame < 2000; frame++) {
        advance(candle, state, 1.f);
        const float flame = candle.color(state, 5, 5, settingsAt(1.f)).B;
        const float wax = candle.color(state, 8, 5, settingsAt(1.f)).B;
        flameAboveWax = flameAboveWax && flame > wax && wax > 0.f &&
                        candle.color(state, 8, 0, settingsAt(1.f)).B == 0.f;
        for (uint8_t row = 0; row < state.rows; row++) {
            for (uint8_t col = 0; col < state.cols; col++) {
                warm = warm &&
                       candle.color(state, row, col, settingsAt(1.f)).H < 0.13f;
            }
        }
    }
    check(flameAboveWax, "the flame burns brighter than the wax below it");
    check(warm, "the candle keeps to warm colours");
}

void checkOceanStaysBelowTheSky() {
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    OceanEffect ocean;
    bool sky = true;
    bool water = true;
    for (const auto &geometry : geometries) {
        EffectState state;
        start(ocean, state, geometry[0], geometry[1]);
        for (uint16_t frame = 0; frame < 2000; frame++) {
            advance(ocean, state, 1.f);
            sky = sky && rowBrightness(ocean, state, 0) == 0.f;
            water = water && rowBrightness(ocean, state, state.rows - 1) > 0.f;
        }
    }
    check(sky, "the waves leave the top row dark");
    check(water, "the sea reaches the bottom row");
}

void checkLavaStaysInTheLamp() {
    LavaLampEffect lava;
    EffectState state;
    start(lava, state, 10, 11);
    bool inside = true;
    bool hot = true;
    for (uint16_t frame = 0; frame < 5000; frame++) {
        advance(lava, state, 1.f);
        const LavaLampState &lamp = state.data.lavaLamp;
        bool anyHot = false;
        for (uint8_t i = 0; i < MAX_BLOBS; i++) {
            inside = inside && lamp.row[i] >= 0.f &&
                     lamp.row[i] <= state.rows - 1 && lamp.col[i] >= 0.f &&
                     lamp.col[i] <= state.cols - 1;
            const uint8_t row = static_cast<uint8_t>(lamp.row[i] + 0.5f);
            const uint8_t col = static_cast<uint8_t>(lamp.col[i] + 0.5f);
            anyHot =
                anyHot || lava.color(state, row, col, settingsAt(1.f)).B == 1.f;
        }
        hot = hot && anyHot;
    }
    check(inside, "the lava stays inside the front");
    check(hot, "there is always lava to see");
}

void checkLightningReachesTheGround() {
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    ThunderstormEffect thunderstorm;
    for (const auto &geometry : geometries) {
        EffectState state;
        start(thunderstorm, state, geometry[0], geometry[1]);
        const ThunderstormState &storm = state.data.thunderstorm;
        uint16_t flashes = 0;
        uint16_t quiet = 0;
        bool connected = true;
        for (uint16_t frame = 0; frame < 5000; frame++) {
            advance(thunderstorm, state, 1.f);
            quiet += storm.flash == 0 ? 1 : 0;
            if (storm.flash != 255) {
                continue;
            }
            flashes++;
            for (uint8_t row = 0; row < state.rows; row++) {
                connected =
                    connected && storm.bolt[row] < state.cols &&
                    thunderstorm
                            .color(state, row, storm.bolt[row], settingsAt(1.f))
                            .B == 1.f &&
                    (row == 0 ||
                     abs(storm.bolt[row] - storm.bolt[row - 1]) <= 1);
            }
        }
        check(flashes > 50 && quiet > flashes,
              "lightning strikes now and then");
        check(connected, "a bolt runs unbroken from the clouds to the ground");
    }
}

void checkLightningKeepsItsDistance() {
    char message[96];
    for (uint8_t speed = EFFECT_SPEED_MIN; speed <= EFFECT_SPEED_MAX; speed++) {
        const uint16_t frameMillis = effectSpeedIntervalMillis(speed);
        ThunderstormEffect thunderstorm;
        EffectState state;
        start(thunderstorm, state, 10, 11);
        uint32_t sinceFlash = 10000;
        uint32_t shortest = 10000;
        uint16_t flashes = 0;
        uint8_t before = 0;
        for (uint32_t frame = 0; frame < 20000; frame++) {
            thunderstorm.step(state, settingsAt(1.f, frameMillis));
            sinceFlash += frameMillis;
            const uint8_t now = state.data.thunderstorm.flash;
            if (now > before) {
                shortest = sinceFlash < shortest ? sinceFlash : shortest;
                sinceFlash = 0;
                flashes++;
            }
            before = now;
        }
        snprintf(message, sizeof message,
                 "lightning at speed %u flashes at most three times a second",
                 speed);
        check(flashes > 100 && shortest * 3 > 1000, message);
    }
}

void checkScannerRunsFromEdgeToEdge() {
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    KnightRiderEffect scanner;
    for (const auto &geometry : geometries) {
        EffectState state;
        start(scanner, state, geometry[0], geometry[1]);
        const uint8_t middle = state.rows / 2;
        bool left = false;
        bool right = false;
        bool oneStep = true;
        uint8_t before = state.data.knightRider.position;
        for (uint16_t frame = 0; frame < 200; frame++) {
            advance(scanner, state, 1.f);
            const uint8_t position = state.data.knightRider.position;
            oneStep =
                oneStep && abs(position - before) == 1 &&
                scanner.color(state, middle, position, settingsAt(1.f)).B ==
                    1.f;
            left = left || position == 0;
            right = right || position == state.cols - 1;
            before = position;
        }
        check(left && right, "the scanner reaches both edges");
        check(oneStep, "the scanner moves one lit column per frame");
        check(rowBrightness(scanner, state, 0) == 0.f &&
                  rowBrightness(scanner, state, state.rows - 1) == 0.f,
              "the scanner keeps to the middle rows");
    }
}

void checkHeartbeatIsOneLine() {
    const uint8_t geometries[][2] = {{8, 8}, {10, 11}, {22, 18}};
    EcgEffect effect;
    for (const auto &geometry : geometries) {
        EffectState state;
        start(effect, state, geometry[0], geometry[1]);
        const EcgState &ecg = state.data.ecg;
        bool connected = true;
        uint8_t highest = state.rows;
        uint8_t previous = 0;
        for (uint16_t frame = 0; frame < 500; frame++) {
            const uint8_t col = ecg.head;
            advance(effect, state, 1.f);
            connected = connected && ecg.bottom[col] < state.rows &&
                        ecg.top[col] <= ecg.bottom[col];
            if (frame > 0) {
                connected = connected && ecg.top[col] <= ecg.bottom[previous] &&
                            ecg.bottom[col] >= ecg.top[previous];
            }
            highest = ecg.top[col] < highest ? ecg.top[col] : highest;
            previous = col;
        }
        check(connected, "the heartbeat is drawn as one line");
        check(highest <= state.rows / 5, "the heartbeat spikes to the top");
    }
}

} // namespace

int main() {
    checkEveryEffectModeHasAnEffect();
    checkColorsStayInRange();
    checkZeroBrightnessIsDark();
    checkEffectsMove();
    checkOversizedGeometryIsClamped();
    checkColorTemperature();
    checkStarfieldLooksLikeStars();
    checkSineTable();
    checkPrecomputedEffectsLookAsBefore();
    checkLongRunsKeepPhasesBounded();
    checkSelectRestartsOnlyOnChange();
    checkFireBurnsFromTheBottom();
    checkSwitchingLeavesNothingBehind();
    checkFireworkRisesAndFillsTheSky();
    checkSnakePlaysByTheRules();
    checkAngles();
    checkSweepingEffectsCoverTheFront();
    checkRadarTurnsClockwise();
    checkCandleStandsUpright();
    checkOceanStaysBelowTheSky();
    checkLavaStaysInTheLamp();
    checkLightningReachesTheGround();
    checkLightningKeepsItsDistance();
    checkScannerRunsFromEdgeToEdge();
    checkHeartbeatIsOneLine();
    return report("mode effects");
}
