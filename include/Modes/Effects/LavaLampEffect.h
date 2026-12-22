#pragma once

#include "Modes/FastMath.h"
#include "Modes/ModeEffect.h"
#include <math.h>

class LavaLampEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        for (float &phase : state.data.lavaLamp.phase) {
            phase = random(1000) / 1000.f;
        }
    }

    void step(EffectState &state, const EffectSettings &) override {
        const float advance[2 * MAX_BLOBS] = {0.0060f, 0.0083f, 0.0047f,
                                              0.0071f, 0.0031f, 0.0023f,
                                              0.0039f, 0.0027f};
        LavaLampState &lamp = state.data.lavaLamp;

        for (uint8_t i = 0; i < MAX_BLOBS; i++) {
            lamp.row[i] =
                (state.rows - 1) * (0.5f + 0.5f * sinTurns(lamp.phase[i]));
            lamp.col[i] = (state.cols - 1) *
                          (0.5f + 0.35f * sinTurns(lamp.phase[MAX_BLOBS + i]));
        }
        advancePhases(lamp.phase, advance, 2 * MAX_BLOBS);
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const LavaLampState &lamp = state.data.lavaLamp;
        const float cells = static_cast<float>(state.rows) * state.cols;
        float heat = 0.f;

        for (uint8_t i = 0; i < MAX_BLOBS; i++) {
            const float dRow = row - lamp.row[i];
            const float dCol = col - lamp.col[i];
            const float size = cells * (0.016f + 0.006f * i);
            heat += size / (dRow * dRow + dCol * dCol + 0.5f);
        }

        if (heat >= 1.f) {
            return HsbColor(0.09f * clampUnit((heat - 1.f) / 3.f), 1.f,
                            settings.brightness);
        }
        const float glow = heat * heat * heat;
        return HsbColor(unitPhase(0.85f + 0.15f * heat), 1.f,
                        settings.brightness * (0.08f + 0.6f * glow));
    }
};
