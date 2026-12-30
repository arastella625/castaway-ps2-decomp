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

    // count strings from a format that takes one string: the number, zero-padded to digits.
    UIStringGenerator(const char *format, int count, int digits); // 0x2E8568
    u32 Size() const { return mCount; } // Wii: a function; inlined on PS2
    // The string at i, or 0 out of range. Declared for INGTarget::UpdatePlateShaders.
    const char *GetString(int i) const; // 0x2E8688
    ~UIStringGenerator(); // 0x2E86B8
};

#endif
