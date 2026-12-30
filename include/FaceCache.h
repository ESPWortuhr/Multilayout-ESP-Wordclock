#pragma once

#include "WordClockState.h"
#include <string.h>

/*
 * The clock asks for its face on every pass of the main loop, although the
 * words change once a minute at most. This keeps the composed face together
 * with everything that went into it.
 */
struct FaceKey {
    uint8_t hour, minute;
    uint8_t clockType, buildType, itIs, minuteVariant, minuteLedCount;
    bool languageVariant[sizeof(GLOBAL::languageVariant)];
    bool layoutVariant[sizeof(GLOBAL::layoutVariant)];
};

inline FaceKey currentFaceKey(uint8_t hour, uint8_t minute) {
    FaceKey key;
    memset(&key, 0, sizeof key); // the padding is compared too
    key.hour = hour;
    key.minute = minute;
    key.clockType = G.clockTypeDef;
    key.buildType = static_cast<uint8_t>(G.buildTypeDef);
    key.itIs = static_cast<uint8_t>(G.itIsVariant);
    key.minuteVariant = static_cast<uint8_t>(G.minuteVariant);
    key.minuteLedCount = G.minuteLedCount;
    memcpy(key.languageVariant, G.languageVariant, sizeof key.languageVariant);
    memcpy(key.layoutVariant, G.layoutVariant, sizeof key.layoutVariant);
    return key;
}

class FaceCache {
public:
    /* Puts the stored face back if it was composed from the same inputs. */
    bool restore(const FaceKey &key) const {
        if (!filled || memcmp(&key, &storedKey, sizeof key) != 0) {
            return false;
        }
        memcpy(frontMatrix, matrix, sizeof matrix);
        memcpy(frontWordId, wordId, sizeof wordId);
        minuteArray = minutes;
        return true;
    }

    void store(const FaceKey &key) {
        storedKey = key;
        memcpy(matrix, frontMatrix, sizeof matrix);
        memcpy(wordId, frontWordId, sizeof wordId);
        minutes = minuteArray;
        filled = true;
    }

private:
    bool filled = false;
    FaceKey storedKey = {};
    uint32_t matrix[MAX_ROW_SIZE] = {0};
    uint8_t wordId[MAX_ROW_SIZE][MAX_COL_SIZE] = {{0}};
    uint8_t minutes = 0;
};
