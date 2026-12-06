#ifndef GAME_UI_TARGETS_TSC5_UISTRINGGENERATOR_H
#define GAME_UI_TARGETS_TSC5_UISTRINGGENERATOR_H

#include "common/types.h"

// Wii: UIStringGenerator, a list of strings a target builds for its movie and frees in its
// destructor (INGTarget keeps four, GOLTarget and LSMTarget several). 8 bytes: the array of
// strings and their count. Only the destructor is known; names ours.
class UIStringGenerator {
public:
    u16 **mStrings; // 0x0
    int mCount;     // 0x4

    ~UIStringGenerator(); // 0x2E86B8
};

#endif
