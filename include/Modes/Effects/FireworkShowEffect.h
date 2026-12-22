#pragma once

#include "Modes/ModeEffect.h"

class FireworkShowEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        if (state.rows == 0 || state.cols == 0) {
            return;
        }

        bool skyIsEmpty = true;
        for (Rocket &rocket : state.data.firework.rockets) {
            advance(rocket, state);
            skyIsEmpty = skyIsEmpty && rocket.stage == ROCKET_IDLE;
        }

        if (skyIsEmpty || random(LAUNCH_ODDS) == 0) {
            launch(state);
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const Rocket *brightest = nullptr;
        float brightestGlow = 0.f;

        for (const Rocket &rocket : state.data.firework.rockets) {
            const float glow = glowAt(rocket, row, col);
            if (glow > brightestGlow) {
                brightestGlow = glow;
                brightest = &rocket;
            }
        }

        if (brightest == nullptr) {
            return HsbColor(0.f, 0.f, 0.f);
        }
        return HsbColor(brightest->hue / 256.f, saturation(*brightest),
                        settings.brightness * brightestGlow);
    }

private:
    enum : uint8_t {
        LAUNCH_ODDS = 10,
        BURST_FRAMES = 16,
        FLASH_FRAMES = 2,
        TAIL_LENGTH = 3
    };

    static void launch(EffectState &state) {
        for (Rocket &rocket : state.data.firework.rockets) {
            if (rocket.stage != ROCKET_IDLE) {
                continue;
            }
            rocket.stage = ROCKET_RISING;
            rocket.row = state.rows - 1;
            rocket.col = static_cast<uint8_t>(random(state.cols));
            rocket.apex = static_cast<uint8_t>(random(state.rows / 2 + 1));
            rocket.hue = static_cast<uint8_t>(random(256));
            return;
        }
    }

    static void advance(Rocket &rocket, const EffectState &state) {
        if (rocket.stage == ROCKET_RISING) {
            if (rocket.row > rocket.apex) {
                rocket.row--;
                return;
            }
            rocket.stage = ROCKET_BURSTING;
            rocket.age = 0;
        } else if (rocket.stage == ROCKET_BURSTING) {
            rocket.age++;
            if (rocket.age >= BURST_FRAMES) {
                rocket.stage = ROCKET_IDLE;
                return;
            }
        } else {
            return;
        }
        expand(rocket, state);
    }

    static void expand(Rocket &rocket, const EffectState &state) {
        const uint8_t smallerSide =
            state.rows < state.cols ? state.rows : state.cols;
        const float remaining =
            1.f - (rocket.age + 1.f) / static_cast<float>(BURST_FRAMES);
        rocket.radius = smallerSide * 0.45f * (1.f - remaining * remaining);
        rocket.fade = remaining + 1.f / BURST_FRAMES;
    }

    static float saturation(const Rocket &rocket) {
        const bool flashing =
            rocket.stage == ROCKET_BURSTING && rocket.age < FLASH_FRAMES;
        return flashing || rocket.stage == ROCKET_RISING ? 0.3f : 1.f;
    }

    static float glowAt(const Rocket &rocket, uint8_t row, uint8_t col) {
        switch (rocket.stage) {
        case ROCKET_RISING:
            return tailGlow(rocket, row, col);
        case ROCKET_BURSTING:
            return burstGlow(rocket, row, col);
        default:
            return 0.f;
        }
    }

    static float tailGlow(const Rocket &rocket, uint8_t row, uint8_t col) {
        if (col != rocket.col || row < rocket.row ||
            row >= rocket.row + TAIL_LENGTH) {
            return 0.f;
        }
        return 1.f - (row - rocket.row) / static_cast<float>(TAIL_LENGTH);
    }

    static float burstGlow(const Rocket &rocket, uint8_t row, uint8_t col) {
        const float dRow = static_cast<float>(row) - rocket.row;
        const float dCol = static_cast<float>(col) - rocket.col;
        const float reach = rocket.radius + 1.f;
        const float squared = dRow * dRow + dCol * dCol;
        if (squared >= reach * reach) {
            return 0.f;
        }

        const float fromRing = fabsf(sqrtf(squared) - rocket.radius);
        const float ring = fromRing < 1.f ? 1.f - fromRing : 0.f;
        const float ember = isEmber(rocket, row, col) ? 0.4f : 0.f;
        return rocket.fade * (ring > ember ? ring : ember);
    }

    static bool isEmber(const Rocket &rocket, uint8_t row, uint8_t col) {
        return (row * 7u + col * 13u + rocket.age * 5u) % 4u == 0;
    }
};
