#include "Transitions/TransitionType.h"

#include "support/check.h"

int main() {
    check(isValidTransitionType(ROTATION), "rotation is a valid stored type");
    check(!isValidTransitionType(13), "13 is rejected");

    check(nextRotationType(NO_TRANSITION) == ROLL_UP,
          "rotation starts with the first effect");
    check(nextRotationType(SNAKE) == ROLL_UP,
          "rotation wraps from the last effect to the first");
    check(nextRotationType(RANDOM) == ROLL_UP,
          "a non-effect value restarts the rotation");

    Transition_t type = SNAKE;
    bool seen[SNAKE + 1] = {};
    for (int i = 0; i < SNAKE; i++) {
        const Transition_t next = nextRotationType(type);
        check(next != type, "rotation never repeats an effect back to back");
        check(!seen[next], "rotation shows every effect once per round");
        seen[next] = true;
        type = next;
    }
    for (int t = ROLL_UP; t <= SNAKE; t++) {
        check(seen[t], "rotation covers every effect");
    }

    return report("transition_rotation");
}
