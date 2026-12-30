/* The stored face comes back only for unchanged inputs. */

#include "WordClockState.h"

GLOBAL G = {};
uint32_t frontMatrix[MAX_ROW_SIZE] = {0};
uint8_t frontWordId[MAX_ROW_SIZE][MAX_COL_SIZE] = {{WORD_ID_NONE}};
uint8_t minuteArray = 0;

#include "FaceCache.h"
#include "support/check.h"

int main() {
    FaceCache cache;
    check(!cache.restore(currentFaceKey(9, 17)), "empty at first");

    frontMatrix[3] = 0x55;
    frontWordId[3][2] = 7;
    minuteArray = 3;
    cache.store(currentFaceKey(9, 17));

    frontMatrix[3] = 0;
    frontWordId[3][2] = 0;
    minuteArray = 0;
    check(cache.restore(currentFaceKey(9, 17)), "same inputs");
    check(frontMatrix[3] == 0x55 && frontWordId[3][2] == 7 && minuteArray == 3,
          "words, word ids and minute dots are back");

    check(!cache.restore(currentFaceKey(9, 18)), "next minute");
    G.itIsVariant = ItIsVariant::Off;
    check(!cache.restore(currentFaceKey(9, 17)), "changed setting");
    return report("face cache");
}
