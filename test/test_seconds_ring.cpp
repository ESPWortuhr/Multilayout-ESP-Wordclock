/*
 * The seconds ring is its own strip section: where it starts comes from the
 * layout, where its LEDs land comes from the mapping. Both are pure, so the
 * wrap-around and direction rules are checked here instead of on a clock.
 */

#include "WordClockState.h"

#include "LedGeometry.h"
#include "SecondsRingMapping.h"
#include "WordClockTypes/ClockType.hpp"

GLOBAL G = {};
uint32_t frontMatrix[MAX_ROW_SIZE] = {0};
uint8_t frontWordId[MAX_ROW_SIZE][MAX_COL_SIZE] = {{WORD_ID_NONE}};

#include "AllLayouts.gen.h"

#include "support/check.h"

namespace {

ClockType *const LAYOUTS[] = {
#define X(name, id, var, i18n) &var,
    CLOCK_TYPES_LIST
#undef X
};

const char *const LAYOUT_NAMES[] = {
#define X(name, id, var, i18n) #name,
    CLOCK_TYPES_LIST
#undef X
};

const size_t LAYOUT_COUNT = sizeof(LAYOUTS) / sizeof(LAYOUTS[0]);

const uint16_t COUNTS[] = {1, 2, 12, 60, 61, 120, 200};

char message[160];

void everySectorHasOneDistinctLed() {
    for (uint16_t count : COUNTS) {
        for (bool reverse : {false, true}) {
            for (uint16_t offset :
                 {uint16_t(0), uint16_t(count / 8), uint16_t(count - 1)}) {
                bool seen[hardwareSettings::MaxRingCount] = {false};
                bool oneToOne = true;
                for (uint16_t sector = 0; sector < count; ++sector) {
                    const uint16_t index = SecondsRingMapping::physicalIndex(
                        sector, count, offset, reverse);
                    if (index >= count || seen[index]) {
                        oneToOne = false;
                        break;
                    }
                    seen[index] = true;
                }
                snprintf(message, sizeof(message),
                         "count %u offset %u reverse %d: sectors map one to "
                         "one onto the ring",
                         count, offset, reverse);
                check(oneToOne, message);
            }
        }
    }
}

void offsetMarksSecondZero() {
    for (uint16_t count : COUNTS) {
        for (bool reverse : {false, true}) {
            const uint16_t offset = count / 8;
            snprintf(message, sizeof(message),
                     "count %u reverse %d: sector 0 sits at the offset", count,
                     reverse);
            check(SecondsRingMapping::physicalIndex(0, count, offset,
                                                    reverse) == offset,
                  message);
        }
    }
}

void directionFollowsReverse() {
    check(SecondsRingMapping::physicalIndex(1, 60, 7, false) == 8,
          "forward ring advances to the next LED");
    check(SecondsRingMapping::physicalIndex(1, 60, 7, true) == 6,
          "reversed ring advances to the previous LED");
    check(SecondsRingMapping::physicalIndex(59, 60, 7, false) == 6,
          "forward ring wraps behind the offset");
    check(SecondsRingMapping::physicalIndex(53, 60, 7, true) == 14,
          "reversed ring wraps behind the offset");
    check(SecondsRingMapping::physicalIndex(0, 0, 0, false) == 0,
          "an empty ring maps to LED zero");
}

void legacyFrameMappingIsKept() {
    for (uint16_t count : {uint16_t(60), uint16_t(120), uint16_t(24),
                           uint16_t(200)}) {
        const uint16_t offset = count / 8;
        bool same = true;
        for (uint16_t i = 0; i < count; ++i) {
            const uint16_t before =
                i < count - offset ? i + offset : i - count + offset;
            if (SecondsRingMapping::physicalIndex(i, count, offset, false) !=
                before) {
                same = false;
            }
        }
        snprintf(message, sizeof(message),
                 "count %u: forward mapping equals the old frame mapping",
                 count);
        check(same, message);
    }
}

void sectorFollowsTheMinute() {
    check(SecondsRingMapping::sectorAt(0, 60) == 0, "second 0 is sector 0");
    check(SecondsRingMapping::sectorAt(999, 60) == 0, "999 ms is sector 0");
    check(SecondsRingMapping::sectorAt(1000, 60) == 1, "1 s is sector 1");
    check(SecondsRingMapping::sectorAt(59999, 60) == 59,
          "last ms of a minute");
    check(SecondsRingMapping::sectorAt(60000, 60) == 0, "next minute restarts");
    check(SecondsRingMapping::sectorAt(30000, 120) == 60,
          "half a minute is half of 120 LEDs");
    check(SecondsRingMapping::sectorAt(59999, 200) == 199,
          "200 LED ring never reaches its count");
    for (uint16_t count : COUNTS) {
        bool below = true;
        for (uint32_t ms = 0; ms < 120000; ms += 37) {
            if (SecondsRingMapping::sectorAt(ms, count) >= count)
                below = false;
        }
        snprintf(message, sizeof(message), "count %u: sector stays below count",
                 count);
        check(below, message);
    }
}

void stepOffsetWraps() {
    check(SecondsRingMapping::stepOffset(59, 60, true) == 0, "plus wraps to 0");
    check(SecondsRingMapping::stepOffset(0, 60, false) == 59,
          "minus wraps to the last LED");
    check(SecondsRingMapping::stepOffset(5, 60, true) == 6,
          "plus steps by one");
    check(SecondsRingMapping::stepOffset(5, 60, false) == 4,
          "minus steps by one");
    check(SecondsRingMapping::stepOffset(0, 0, true) == 0, "empty ring stays");
}

void ringFollowsTheFrontEnd() {
    G.buildTypeDef = BuildTypeDef::Normal;
    G.minuteLedCount = MINUTE_LEDS_WIRED_4;
    for (size_t i = 0; i < LAYOUT_COUNT; i++) {
        ClockType *layout = LAYOUTS[i];
        const LedGeometry off = ledGeometry(*layout, 0);
        const LedGeometry on = ledGeometry(*layout, 60);

        snprintf(message, sizeof(message),
                 "%s: ring starts at the same LED with or without it",
                 LAYOUT_NAMES[i]);
        check(off.ringStart == on.ringStart, message);

        snprintf(message, sizeof(message),
                 "%s: the strip holds the ring and everything in front of it",
                 LAYOUT_NAMES[i]);
        check(on.installed >= on.ringStart + 60 &&
                  on.installed >= off.installed,
              message);

        snprintf(message, sizeof(message),
                 "%s: the strip without ring ends where the front ends",
                 LAYOUT_NAMES[i]);
        check(off.installed == layout->numPixelsFront(), message);

        snprintf(message, sizeof(message),
                 "%s: ring starts behind the word matrix cells",
                 LAYOUT_NAMES[i]);
        check(on.ringStart >=
                  layout->rowsWordMatrix() * layout->colsWordMatrix(),
              message);
    }
}

} // namespace

int main() {
    everySectorHasOneDistinctLed();
    offsetMarksSecondZero();
    directionFollowsReverse();
    legacyFrameMappingIsKept();
    sectorFollowsTheMinute();
    stepOffsetWraps();
    ringFollowsTheFrontEnd();
    return report("seconds_ring");
}
