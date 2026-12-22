#pragma once

#include "Modes/ModeEffect.h"

class WaterDropEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        const uint8_t lifetime = lifetimeOf(state);
        bool mayFall = random(6) == 0;

        for (WaterDrop &drop : state.data.waterDrops.drops) {
            if (drop.falling) {
                drop.age++;
                drop.falling = drop.age < lifetime;
            } else if (mayFall) {
                drop.row = static_cast<uint8_t>(random(state.rows));
                drop.col = static_cast<uint8_t>(random(state.cols));
                drop.age = 0;
                drop.falling = true;
                mayFall = false;
            }
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const uint8_t lifetime = lifetimeOf(state);
        float crest = 0.f;
        for (const WaterDrop &drop : state.data.waterDrops.drops) {
            if (drop.falling) {
                crest += rippleAt(drop, lifetime, row, col);
            }
        }
        crest = clampUnit(crest);
        return HsbColor(0.6f - 0.08f * crest, 1.f - 0.5f * crest,
                        settings.brightness * (0.1f + 0.9f * crest));
    }

private:
    static uint8_t lifetimeOf(const EffectState &state) {
        return state.rows > state.cols ? state.rows + 6 : state.cols + 6;
    }

    static float rippleAt(const WaterDrop &drop, uint8_t lifetime, uint8_t row,
                          uint8_t col) {
        const float dRow = static_cast<float>(row) - drop.row;
        const float dCol = static_cast<float>(col) - drop.col;
        const float radius = drop.age * 0.5f;
        const float reach = radius + 1.f;
        const float squared = dRow * dRow + dCol * dCol;
        if (squared >= reach * reach) {
            return 0.f;
        }

        const float distance = sqrtf(squared);
        const float fade = 1.f - drop.age / static_cast<float>(lifetime);

        const float outer = ringGlow(distance, radius);
        const float inner =
            radius >= 3.f ? 0.5f * ringGlow(distance, radius - 3.f) : 0.f;
        return fade * (outer > inner ? outer : inner);
    }
};
