#pragma once

#include "WordClockState.h"
#include <stdint.h>
#include <string.h>

struct ModeEntry {
    uint8_t command;
    const char *name;
};

struct ModeTable {
    const ModeEntry *entries;
    uint8_t count;

    const ModeEntry *begin() const { return entries; }
    const ModeEntry *end() const { return entries + count; }
};

inline ModeTable modeTable() {
    static const ModeEntry entries[] = {
        {COMMAND_MODE_WORD_CLOCK, "Wordclock"},
        {COMMAND_MODE_SECONDS, "Seconds"},
        {COMMAND_MODE_SCROLLINGTEXT, "Scrollingtext"},
        {COMMAND_MODE_RAINBOWCYCLE, "Rainbowcycle"},
        {COMMAND_MODE_RAINBOW, "Rainbow"},
        {COMMAND_MODE_FIRE, "Fire"},
        {COMMAND_MODE_PLASMA, "Plasma"},
        {COMMAND_MODE_STARFIELD, "Starfield"},
        {COMMAND_MODE_AURORA, "Aurora"},
        {COMMAND_MODE_MATRIX, "Matrix"},
        {COMMAND_MODE_FIREWORK, "Firework"},
        {COMMAND_MODE_SNAKE, "Snake"},
        {COMMAND_MODE_CANDLE, "Candle"},
        {COMMAND_MODE_RADAR, "Radar"},
        {COMMAND_MODE_SPIRAL, "Spiral"},
        {COMMAND_MODE_WATER_DROPS, "Waterdrops"},
        {COMMAND_MODE_OCEAN, "Ocean"},
        {COMMAND_MODE_LAVA_LAMP, "Lavalamp"},
        {COMMAND_MODE_THUNDERSTORM, "Thunderstorm"},
        {COMMAND_MODE_KNIGHT_RIDER, "Knightrider"},
        {COMMAND_MODE_ECG, "Ecg"},
        {COMMAND_MODE_COLOR, "Color"},
        {COMMAND_MODE_DIGITAL_CLOCK, "Digitalclock"},
        {COMMAND_MODE_SYMBOL, "Symbol"},
    };
    return {entries, sizeof(entries) / sizeof(entries[0])};
}

inline const ModeEntry *findModeByCommand(uint16_t command) {
    for (const ModeEntry &mode : modeTable()) {
        if (mode.command == command) {
            return &mode;
        }
    }
    return nullptr;
}

inline const ModeEntry *findModeByName(const char *name) {
    for (const ModeEntry &mode : modeTable()) {
        if (strcmp(mode.name, name) == 0) {
            return &mode;
        }
    }
    return nullptr;
}

inline bool isValidModeCommand(uint16_t command) {
    return command == COMMAND_IDLE || command == COMMAND_MODE_TRANSITION ||
           findModeByCommand(command) != nullptr;
}

inline const char *modeName(uint8_t prog) {
    const ModeEntry *mode = findModeByCommand(
        isWordClockMode(prog) ? COMMAND_MODE_WORD_CLOCK : prog);
    return mode != nullptr ? mode->name : nullptr;
}

inline uint8_t nextMode(uint8_t prog) {
    const ModeTable modes = modeTable();
    const ModeEntry *mode = findModeByCommand(
        prog == COMMAND_IDLE ? COMMAND_MODE_WORD_CLOCK : prog);
    if (mode == nullptr || mode + 1 == modes.end()) {
        return modes.begin()->command;
    }
    return (mode + 1)->command;
}
