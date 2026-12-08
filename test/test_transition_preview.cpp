#include "Transitions/TransitionPreview.h"

#include "support/check.h"

TransitionPreview transitionPreview;

namespace {

struct Clock {
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
};

void step(TransitionPreview &preview, Clock &shown, const Clock &real,
          bool animating, uint32_t now) {
    shown.hour = real.hour;
    shown.minute = real.minute;
    shown.second = real.second;
    preview.apply(shown.hour, shown.minute, shown.second, 5, animating, now);
}

void idleDoesNothing() {
    TransitionPreview preview;
    Clock real = {10, 20, 0};
    Clock shown = real;
    step(preview, shown, real, false, 0);
    check(!preview.active(), "idle: nothing active");
    check(shown.hour == 10 && shown.minute == 20, "idle: real time is shown");
}

void onceShowsTheNextFaceAndReturns() {
    TransitionPreview preview;
    Clock real = {10, 20, 0};
    Clock shown = real;

    preview.playOnce(1000);
    step(preview, shown, real, false, 1000);
    check(shown.hour == 10 && shown.minute == 25,
          "once: the face moves one step ahead");

    step(preview, shown, real, true, 1100);
    step(preview, shown, real, true, 3000);
    check(shown.minute == 25, "once: held while the transition runs");

    step(preview, shown, real, false, 3100);
    check(shown.minute == 25, "once: held a moment after the transition");

    step(preview, shown, real, false, 3100 + TransitionPreview::HoldMs);
    check(!preview.active(), "once: ends on its own");
    check(shown.hour == 10 && shown.minute == 20,
          "once: the real time comes back");
}

void onceWithoutTransitionStillEnds() {
    TransitionPreview preview;
    Clock real = {8, 0, 0};
    Clock shown = real;

    preview.playOnce(0);
    step(preview, shown, real, false, 0);
    check(shown.minute == 5, "no transition: the face still moves");

    const uint32_t settled = TransitionPreview::SettleMs;
    step(preview, shown, real, false, settled);
    check(preview.active(), "no transition: held after settling");

    step(preview, shown, real, false, settled + TransitionPreview::HoldMs);
    check(!preview.active(), "no transition: ends after settle and hold");
}

void onceWrapsTheHour() {
    TransitionPreview preview;
    Clock real = {23, 55, 0};
    Clock shown = real;

    preview.playOnce(0);
    step(preview, shown, real, false, 0);
    check(shown.hour == 0 && shown.minute == 0,
          "once: 23:55 moves on to 00:00");
}

void cycleWalksThroughTheFaces() {
    TransitionPreview preview;
    Clock real = {9, 0, 1};
    Clock shown = real;

    preview.setTimeCycle(true);
    step(preview, shown, real, false, 0);
    check(shown.hour == 9 && shown.minute == 0,
          "cycle: starts at the real time");

    real.second = 2;
    step(preview, shown, real, false, 1000);
    check(shown.minute == 5, "cycle: steps on an even second");

    step(preview, shown, real, false, 1100);
    check(shown.minute == 5, "cycle: one step per second");

    real.second = 3;
    step(preview, shown, real, false, 2000);
    check(shown.minute == 5, "cycle: no step on an odd second");

    real.second = 4;
    step(preview, shown, real, true, 3000);
    check(shown.minute == 5, "cycle: no step while a transition runs");

    real.second = 6;
    step(preview, shown, real, false, 5000);
    check(shown.minute == 10, "cycle: steps again once idle");
}

void cycleOffRestoresTheCapturedTime() {
    TransitionPreview preview;
    Clock real = {9, 0, 1};
    Clock shown = real;

    preview.setTimeCycle(true);
    step(preview, shown, real, false, 0);
    real.second = 2;
    step(preview, shown, real, false, 1000);
    check(shown.minute == 5, "cycle off: stepped before");

    preview.setTimeCycle(false);
    uint8_t hour = shown.hour;
    uint8_t minute = shown.minute;
    preview.apply(hour, minute, 3, 5, false, 2000);
    check(!preview.timeCycle(), "cycle off: no longer cycling");
    check(hour == 9 && minute == 0,
          "cycle off: an unsynced clock gets its time back");
}

void onceIsIgnoredWhileCycling() {
    TransitionPreview preview;
    preview.setTimeCycle(true);
    preview.playOnce(0);
    check(preview.timeCycle(), "cycling: preview does not stop the cycle");
}

} // namespace

int main() {
    idleDoesNothing();
    onceShowsTheNextFaceAndReturns();
    onceWithoutTransitionStillEnds();
    onceWrapsTheHour();
    cycleWalksThroughTheFaces();
    cycleOffRestoresTheCapturedTime();
    onceIsIgnoredWhileCycling();
    return report("transition_preview");
}
