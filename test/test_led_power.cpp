/*
 * The power limiter scales the whole frame by one gain so the estimated draw
 * stays inside the budget. The gain must never exceed full scale, must be
 * monotonic in the load, and must leave a frame within budget untouched.
 */

#include "HardwareSettings.h"
#include "LedPower.h"

#include "support/check.h"

using namespace ledPower;

int main() {
    check(estimate(10, 0) == 10, "idle draw is one mA per pixel");
    check(estimate(0, 255) == ChannelMa, "full channel draws channel mA");
    check(estimate(0, 1) == 1, "estimate rounds partial channels up");

    check(target(100, 0, 0) == Full, "dark frame is never limited");
    check(target(100, 3000, 5000) == Full, "frame within budget is not scaled");
    check(target(100, 255 * 300, 100) == 0, "budget below idle goes dark");
    check(target(100, 255 * 300, 50) == 0, "budget under idle goes dark");

    const uint16_t pixels = 114;
    const uint32_t sum = 255u * 3 * pixels;
    const uint16_t budget = 1700;
    const uint8_t gain = target(pixels, sum, budget);
    check(gain > 0 && gain < Full, "overloaded frame gets a partial gain");

    uint32_t scaled = 0;
    for (uint32_t i = 0; i < sum / 255; ++i)
        scaled += scale(255, gain);
    check(estimate(pixels, scaled) <= budget,
          "scaled frame stays within the budget");

    uint8_t previous = Full;
    bool monotonic = true;
    for (uint32_t load = 1; load < sum * 2; load += 997) {
        const uint8_t current = target(pixels, load, budget);
        if (current > previous)
            monotonic = false;
        previous = current;
    }
    check(monotonic, "gain never rises with more load");

    check(scale(255, Full) == 255, "full gain keeps a channel");
    check(scale(255, 0) == 0, "zero gain blanks a channel");
    check(scale(100, 128) == 50, "half gain halves a channel");

    const hardwareSettings::Settings defaults =
        hardwareSettings::factoryDefaults();
    check(defaults.has(hardwareSettings::PowerEnabled),
          "factory defaults enable the power limit");
    check(defaults.supplyMa == POWER_SUPPLY_MA &&
              defaults.reserveMa == POWER_RESERVE_MA,
          "factory defaults use the configured budget");
    check(defaults.supplyMa > defaults.reserveMa, "budget is positive");
    return report("test_led_power");
}
