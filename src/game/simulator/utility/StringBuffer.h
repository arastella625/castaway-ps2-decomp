#ifndef GAME_SIMULATOR_UTILITY_STRINGBUFFER_H
#define GAME_SIMULATOR_UTILITY_STRINGBUFFER_H

#include "common/types.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class StringBuffer {
public:
    u32 field_0x0; // 0x00

    u32 c_str() const;
    u32 buffer();
    void copy(const StringBuffer &other); // 0x262D98
    int length() const;                   // 0x262BB0
    void append(const char *text, int count); // 0x262BE0, -1 for the whole string
};

#endif
