#ifndef GAME_SIMULATOR_CORE2_IFFSLOTDESCLIST_H
#define GAME_SIMULATOR_CORE2_IFFSLOTDESCLIST_H

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/cXObject.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class IFFSlotDescList {
public:
    u8 pad_0x0[0x54];
    eastl::vector<SlotDescriptor, eastl::allocator> mSlots; // 0x54
    s32 field_0x64; // 0x64

    int GetStringSetID() const;
    void SetStringSetID(int a);
    int GetDataSourceType() const;
    void AddRef();
    int GetNumSlots();
    SlotDescriptor *GetSlot(int i);
};

#endif
