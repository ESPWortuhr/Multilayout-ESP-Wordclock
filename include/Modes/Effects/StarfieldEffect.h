#pragma once

#include "Modes/ModeEffect.h"

class StarfieldEffect : public IModeEffect {
public:
    enum : uint16_t { WARM_KELVIN = 2700, COOL_KELVIN = 6500 };

    void step(EffectState &state, const EffectSettings &) override {
        Star *stars = state.data.starfield.stars;
        uint8_t alive = 0;

        for (uint8_t i = 0; i < MAX_STARS; i++) {
            Star &star = stars[i];
            if (!isAlive(star)) {
                continue;
            }
            if (star.rising) {
                const uint16_t level = star.level + star.speed * 3u;
                star.level = level >= 255 ? 255 : static_cast<uint8_t>(level);
                star.rising = star.level < 255;
            } else {
                star.level =
                    star.level <= star.speed
                        ? 0
                        : static_cast<uint8_t>(star.level - star.speed);
            }
            alive += isAlive(star) ? 1 : 0;
        }

        if (alive < targetStars(state) && random(2) == 0) {
            spawn(state);
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const Star *stars = state.data.starfield.stars;

        for (uint8_t i = 0; i < MAX_STARS; i++) {
            const Star &star = stars[i];
            if (star.level == 0 || star.row != row || star.col != col) {
                continue;
            }
            return white(star.warmth, settings.brightness *
                                          (star.peak / 255.f) *
                                          (star.level / 255.f));
        }

        return HsbColor(0.f, 0.f, 0.f);
    }

    static uint8_t targetStars(const EffectState &state) {
        const uint16_t cells = static_cast<uint16_t>(state.rows) * state.cols;
        const uint16_t target = (cells * 12u + 50u) / 100u;
        if (target < 1) {
            return 1;
        }
        return target > MAX_STARS ? MAX_STARS : static_cast<uint8_t>(target);
    }

    static HsbColor white(uint8_t warmth, float brightness) {
        static const uint8_t HUE[WHITE_STEPS] = {20, 20, 19, 19, 19,
                                                 19, 20, 22, 35};
        static const uint8_t SATURATION[WHITE_STEPS] = {168, 133, 106, 83, 64,
                                                        46,  31,  17,  5};

        const uint16_t position =
            static_cast<uint16_t>(warmth) * (WHITE_STEPS - 1);
        const uint8_t index = static_cast<uint8_t>(position / 255u);
        if (index >= WHITE_STEPS - 1) {
            return HsbColor(HUE[WHITE_STEPS - 1] / 255.f,
                            SATURATION[WHITE_STEPS - 1] / 255.f, brightness);
        }

        const float fraction = (position % 255u) / 255.f;
        const float hue = HUE[index] + (HUE[index + 1] - HUE[index]) * fraction;
        const float saturation =
            SATURATION[index] +
            (SATURATION[index + 1] - SATURATION[index]) * fraction;
        return HsbColor(hue / 255.f, saturation / 255.f, brightness);
    }

private:
    enum : uint8_t { WHITE_STEPS = 9 };

    static bool isAlive(const Star &star) {
        return star.rising || star.level > 0;
    }

    static bool occupied(const Star *stars, uint8_t row, uint8_t col) {
        for (uint8_t i = 0; i < MAX_STARS; i++) {
            if (isAlive(stars[i]) && stars[i].row == row &&
                stars[i].col == col) {
                return true;
            }
        }
        return false;
    }

    static void spawn(EffectState &state) {
        if (state.rows == 0 || state.cols == 0) {
            return;
        }
        Star *stars = state.data.starfield.stars;

        for (uint8_t i = 0; i < MAX_STARS; i++) {
            Star &star = stars[i];
            if (isAlive(star)) {
                continue;
            }
            for (uint8_t attempt = 0; attempt < 4; attempt++) {
                const uint8_t row = static_cast<uint8_t>(random(state.rows));
                const uint8_t col = static_cast<uint8_t>(random(state.cols));
                if (occupied(stars, row, col)) {
                    continue;
                }
                star.row = row;
                star.col = col;
                star.level = 0;
                star.peak = static_cast<uint8_t>(random(1, 256));
                star.warmth = static_cast<uint8_t>(random(0, 256));
                star.speed = static_cast<uint8_t>(random(2, 9));
                star.rising = true;
                return;
            }
            return;
        }
    }
};
