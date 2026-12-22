#pragma once

#include "Modes/ModeEffect.h"

class CandleEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        CandleState &candle = state.data.candle;
        candle.height = 1.f;
        candle.targetHeight = 1.f;
    }

    void step(EffectState &state, const EffectSettings &) override {
        CandleState &candle = state.data.candle;
        if (random(3) == 0) {
            candle.targetHeight = random(65, 101) / 100.f;
            candle.targetSway = random(-100, 101) / 100.f;
        }
        candle.height += (candle.targetHeight - candle.height) * 0.4f;
        candle.sway += (candle.targetSway - candle.sway) * 0.25f;
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const CandleState &candle = state.data.candle;
        const float fromCentre = col - (state.cols - 1) / 2.f;
        const float wick = state.rows * 0.65f;

        if (row >= wick) {
            const bool wax = fabsf(fromCentre) <= state.cols * 0.14f;
            return HsbColor(0.09f, 0.6f,
                            wax ? settings.brightness * 0.3f * candle.height
                                : 0.f);
        }

        const float flameHeight = state.rows * 0.55f * candle.height;
        const float rise = (wick - row) / flameHeight;
        const float bend = candle.sway * rise * state.cols * 0.08f;
        const float offset = fabsf(fromCentre - bend);
        const float width = state.cols * 0.17f * flameWidth(rise);

        if (rise <= 1.f && offset <= width) {
            const float edge = offset / width;
            return HsbColor(0.115f - 0.05f * rise - 0.02f * edge,
                            0.65f + 0.35f * (rise > edge ? rise : edge),
                            settings.brightness * candle.height *
                                (1.f - 0.4f * edge));
        }
        return HsbColor(
            0.06f, 1.f,
            settings.brightness * 0.2f * candle.height *
                halo(state, wick - flameHeight / 2.f - row, fromCentre));
    }

private:
    static float flameWidth(float rise) {
        return rise < 0.35f ? 0.6f + rise * 1.15f
                            : clampUnit(1.f - (rise - 0.35f) * 1.3f);
    }

    static float halo(const EffectState &state, float dRow, float dCol) {
        const float reach = state.cols * 0.5f;
        return clampUnit(1.f - sqrtf(dRow * dRow + dCol * dCol) / reach);
    }
};
