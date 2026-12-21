#pragma once

#include "Modes/FastMath.h"
#include "Modes/ModeEffect.h"
#include <math.h>

class PlasmaEffect : public IModeEffect {
public:
    void step(EffectState &state, const EffectSettings &) override {
        const float turn = 0.15915494f;
        const float t = 0.08f;
        const float advance[PHASES] = {t * turn,         1.3f * t * turn,
                                       0.7f * t * turn,  1.1f * t * turn,
                                       0.37f * t * turn, 0.29f * t * turn,
                                       0.02f * t};
        PlasmaState &plasma = state.data.plasma;
        const float *phase = plasma.phase;

        for (uint8_t col = 0; col < state.cols; col++) {
            plasma.colWave[col] = sinTurns(
                normalizedCol(state, col) * 0.55f * turn + phase[COLUMN]);
        }
        for (uint8_t row = 0; row < state.rows; row++) {
            plasma.rowWave[row] =
                sinTurns(normalizedRow(state, row) * 0.45f * turn - phase[ROW]);
        }
        plasma.offsetX = 3.f * sinTurns(phase[CENTRE_X]) - 5.5f;
        plasma.offsetY = 3.f * cosTurns(phase[CENTRE_Y]) - 5.f;
        plasma.diagonal = phase[DIAGONAL];
        plasma.radial = phase[RADIAL];
        plasma.hue = phase[HUE];

        advancePhases(plasma.phase, advance, PHASES);
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const float turn = 0.15915494f;
        const PlasmaState &plasma = state.data.plasma;
        const float x = normalizedCol(state, col);
        const float y = normalizedRow(state, row);
        const float dx = x + plasma.offsetX;
        const float dy = y + plasma.offsetY;

        const float value =
            plasma.colWave[col] + plasma.rowWave[row] +
            sinTurns((x + y) * 0.32f * turn + plasma.diagonal) +
            sinTurns(sqrtf(dx * dx + dy * dy) * 0.7f * turn - plasma.radial);

        return HsbColor(unitPhase(value / 8.f + plasma.hue), 1.f,
                        settings.brightness);
    }

private:
    enum Phase : uint8_t {
        COLUMN,
        ROW,
        DIAGONAL,
        RADIAL,
        CENTRE_X,
        CENTRE_Y,
        HUE,
        PHASES
    };
};
