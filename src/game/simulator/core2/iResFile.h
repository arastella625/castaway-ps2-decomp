#ifndef GAME_SIMULATOR_CORE2_IRESFILE_H
#define GAME_SIMULATOR_CORE2_IRESFILE_H

#include "common/types.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
enum SCID { };

class iResFile {
public:
    u8 pad_0x0[0x4];
    s32 field_0x4; // 0x04

    s32 GetError();
    void SetError(int value);
    // Wii: SCID, a class ID for the resource file family's own dynamic cast. 0x10 is iResFile.
    iResFile *_dyncastimpl(SCID id);
};

#endif
