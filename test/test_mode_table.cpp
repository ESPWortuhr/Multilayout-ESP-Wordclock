#include "Modes/ModeEffects.h"
#include "Modes/ModeTable.h"

#include "support/check.h"

namespace {

const ModeEntry EXPECTED[] = {{COMMAND_MODE_WORD_CLOCK, "Wordclock"},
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
                              {COMMAND_MODE_SYMBOL, "Symbol"}};
const uint8_t EXPECTED_COUNT = sizeof(EXPECTED) / sizeof(EXPECTED[0]);

bool isExpected(uint16_t command) {
    for (const ModeEntry &mode : EXPECTED) {
        if (mode.command == command) {
            return true;
        }
    }
    return false;
}

void testNames() {
    check(modeTable().count == EXPECTED_COUNT, "table lists every mode once");
    for (const ModeEntry &mode : EXPECTED) {
        const ModeEntry *found = findModeByName(mode.name);
        check(found != nullptr && found->command == mode.command, mode.name);
        const char *name = modeName(mode.command);
        check(name != nullptr && strcmp(name, mode.name) == 0, mode.name);
    }
    check(findModeByName("") == nullptr, "empty name is ignored");
    check(findModeByName("plasma") == nullptr, "names are case sensitive");
    check(strcmp(modeName(COMMAND_IDLE), "Wordclock") == 0,
          "idle reports the word clock");
    check(strcmp(modeName(COMMAND_MODE_TRANSITION), "Wordclock") == 0,
          "transition reports the word clock");
    check(modeName(PLACEHOLDER_MAX_MODE) == nullptr,
          "unknown mode has no name");
}

void testButtonOrder() {
    for (uint8_t i = 0; i < EXPECTED_COUNT; i++) {
        check(nextMode(EXPECTED[i].command) ==
                  EXPECTED[(i + 1) % EXPECTED_COUNT].command,
              EXPECTED[i].name);
    }
    check(nextMode(COMMAND_IDLE) == COMMAND_MODE_SECONDS,
          "idle steps on from the word clock");
    check(nextMode(COMMAND_MODE_TRANSITION) == COMMAND_MODE_WORD_CLOCK,
          "transition steps to the first mode");
}

void testValidity() {
    for (uint16_t command = 0; command <= 600; command++) {
        const bool expected = command == COMMAND_IDLE ||
                              command == COMMAND_MODE_TRANSITION ||
                              isExpected(command);
        check(isValidModeCommand(command) == expected, "mode validity");
        if (command <= UINT8_MAX &&
            modeEffectFor(static_cast<uint8_t>(command)) != nullptr) {
            check(findModeByCommand(command) != nullptr,
                  "every effect is in the table");
        }
    }
    for (const ModeEntry &mode : modeTable()) {
        check(mode.command < PLACEHOLDER_MAX_MODE ||
                  (mode.command > COMMAND_SET_TIME &&
                   mode.command < COMMAND_SET_BIRTHDAYS),
              "modes stay out of the settings and requests");
    }
}

} // namespace

int main() {
    testNames();
    testButtonOrder();
    testValidity();
    return report("mode_table");
}
