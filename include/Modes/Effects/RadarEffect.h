#pragma once

#include "Modes/FastMath.h"
#include "Modes/ModeEffect.h"
#include <math.h>

class RadarEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        for (RadarBlip &blip : state.data.radar.blips) {
            place(blip, state);
        }
    }

    void step(EffectState &state, const EffectSettings &) override {
        RadarState &radar = state.data.radar;
        const float sweep = 1.f / 40.f;
        radar.beam = wrapTurns(radar.beam + sweep);

        for (RadarBlip &blip : radar.blips) {
            if (behindBeam(state, blip.row, blip.col) < sweep) {
                blip.level = 255;
            } else if (blip.level > 0) {
                blip.level = dimmed(blip.level, 9);
                if (blip.level == 0) {
                    place(blip, state);
                }
            }
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const float trail = clampUnit(1.f - behindBeam(state, row, col) / 0.4f);
        const float glow = trail * trail;

        for (const RadarBlip &blip : state.data.radar.blips) {
            const float level = blip.level / 255.f;
            if (blip.row == row && blip.col == col && level > glow) {
                return HsbColor(1.f / 3.f, 0.35f, settings.brightness * level);
            }
        }
        return HsbColor(1.f / 3.f, 1.f, settings.brightness * glow);
    }

private:
    static float behindBeam(const EffectState &state, uint8_t row,
                            uint8_t col) {
        return wrapTurns(state.data.radar.beam -
                         turnsTowards(row - (state.rows - 1) / 2.f,
                                      col - (state.cols - 1) / 2.f));
    }

    static void place(RadarBlip &blip, const EffectState &state) {
        blip.row = static_cast<uint8_t>(random(state.rows));
        blip.col = static_cast<uint8_t>(random(state.cols));
        blip.level = 0;
    }
};
