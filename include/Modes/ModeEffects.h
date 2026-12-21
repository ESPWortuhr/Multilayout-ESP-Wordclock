#pragma once

#include "Modes/Effects/AuroraEffect.h"
#include "Modes/Effects/MatrixEffect.h"
#include "Modes/Effects/PlasmaEffect.h"
#include "Modes/Effects/StarfieldEffect.h"
#include "Modes/ModeEffect.h"

inline IModeEffect *modeEffectFor(uint8_t prog) {
    static PlasmaEffect plasma;
    static StarfieldEffect starfield;
    static AuroraEffect aurora;
    static MatrixEffect matrix;

    switch (prog) {
    case COMMAND_MODE_PLASMA:
        return &plasma;
    case COMMAND_MODE_STARFIELD:
        return &starfield;
    case COMMAND_MODE_AURORA:
        return &aurora;
    case COMMAND_MODE_MATRIX:
        return &matrix;
    default:
        return nullptr;
    }
}
