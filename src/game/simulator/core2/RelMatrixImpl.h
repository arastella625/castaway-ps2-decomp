#ifndef GAME_SIMULATOR_CORE2_RELMATRIXIMPL_H
#define GAME_SIMULATOR_CORE2_RELMATRIXIMPL_H

#include "common/types.h"
#include "common/eastl.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// Wii: RelInt, one relationship value.
typedef int RelInt;

// Wii: RelArray, one Sim's row: the values, then the key (the Sim's ID).
struct RelArray {
    eastl::vector<RelInt, eastl::allocator> mValues; // 0x00
    int mKey;                                        // 0x10
};

class RelMatrixImpl {
public:
    u8 pad_0x0[0x4];
    eastl::vector<RelArray *, eastl::allocator> mArrays; // 0x04

    int Init();
    int CountKeys();
    int GetNthKey(int n);
    RelArray **FindArray(int key); // 0x1DF730, the out-of-line copy
    // FindArray as GetValue inlines it.
    RelArray **FindArrayInline(int key)
    {
        RelArray **it = mArrays.begin();
        while (it != mArrays.end() && (*it)->mKey != key)
            ++it;
        return it;
    }
    int GetArraySize(int key);
    int GetValue(int key, int index);
};

#endif
