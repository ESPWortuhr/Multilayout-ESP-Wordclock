#pragma once

#include "Modes/Effects/AuroraEffect.h"
#include "Modes/Effects/CandleEffect.h"
#include "Modes/Effects/EcgEffect.h"
#include "Modes/Effects/FireEffect.h"
#include "Modes/Effects/FireworkShowEffect.h"
#include "Modes/Effects/KnightRiderEffect.h"
#include "Modes/Effects/LavaLampEffect.h"
#include "Modes/Effects/MatrixEffect.h"
#include "Modes/Effects/OceanEffect.h"
#include "Modes/Effects/PlasmaEffect.h"
#include "Modes/Effects/RadarEffect.h"
#include "Modes/Effects/RainbowCycleEffect.h"
#include "Modes/Effects/RainbowEffect.h"
#include "Modes/Effects/SnakeGameEffect.h"
#include "Modes/Effects/SpiralEffect.h"
#include "Modes/Effects/StarfieldEffect.h"
#include "Modes/Effects/ThunderstormEffect.h"
#include "Modes/Effects/WaterDropEffect.h"
#include "Modes/ModeEffect.h"

inline IModeEffect *modeEffectFor(uint8_t prog) {
    static RainbowCycleEffect rainbowCycle;
    static RainbowEffect rainbow;
    static FireEffect fire;
    static PlasmaEffect plasma;
    static StarfieldEffect starfield;
    static AuroraEffect aurora;
    static MatrixEffect matrix;
    static FireworkShowEffect firework;
    static SnakeGameEffect snake;
    static CandleEffect candle;
    static RadarEffect radar;
    static SpiralEffect spiral;
    static WaterDropEffect waterDrops;
    static OceanEffect ocean;
    static LavaLampEffect lavaLamp;
    static ThunderstormEffect thunderstorm;
    static KnightRiderEffect knightRider;
    static EcgEffect ecg;

    switch (prog) {
    case COMMAND_MODE_RAINBOWCYCLE:
        return &rainbowCycle;
    case COMMAND_MODE_RAINBOW:
        return &rainbow;
    case COMMAND_MODE_FIRE:
        return &fire;
    case COMMAND_MODE_PLASMA:
        return &plasma;
    case COMMAND_MODE_STARFIELD:
        return &starfield;
    case COMMAND_MODE_AURORA:
        return &aurora;
    case COMMAND_MODE_MATRIX:
        return &matrix;
    case COMMAND_MODE_FIREWORK:
        return &firework;
    case COMMAND_MODE_SNAKE:
        return &snake;
    case COMMAND_MODE_CANDLE:
        return &candle;
    case COMMAND_MODE_RADAR:
        return &radar;
    case COMMAND_MODE_SPIRAL:
        return &spiral;
    case COMMAND_MODE_WATER_DROPS:
        return &waterDrops;
    case COMMAND_MODE_OCEAN:
        return &ocean;
    case COMMAND_MODE_LAVA_LAMP:
        return &lavaLamp;
    case COMMAND_MODE_THUNDERSTORM:
        return &thunderstorm;
    case COMMAND_MODE_KNIGHT_RIDER:
        return &knightRider;
    case COMMAND_MODE_ECG:
        return &ecg;
    default:
        return nullptr;
    }
}
