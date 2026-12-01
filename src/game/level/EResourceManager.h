#ifndef GAME_LEVEL_ERESOURCEMANAGER_H
#define GAME_LEVEL_ERESOURCEMANAGER_H

#include "common/types.h"

class EResource;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class EResourceManager {
public:
    // Wii: DelRef's mode argument; EResource::DelRef passes 1.
    typedef int DelRefMode;

    int GetAllocationFlags() const;
    bool CanCache();
    // Wii: EResource's destructor calls it on the owning manager.
    void ResourceDestructing(EResource *resource); // 0x412B00
    // Wii: EResource::DelRef hands owned resources here.
    void DelRef(EResource *resource, DelRefMode mode); // 0x40DFA0
};

#endif
