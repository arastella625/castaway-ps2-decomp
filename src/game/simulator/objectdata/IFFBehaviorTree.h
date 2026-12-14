#ifndef GAME_SIMULATOR_OBJECTDATA_IFFBEHAVIORTREE_H
#define GAME_SIMULATOR_OBJECTDATA_IFFBEHAVIORTREE_H

#include "common/types.h"

class ObjectDataID;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class IFFBehaviorTree {
public:
    u8 pad_0x0[0x60];
    s32 field_0x60; // 0x60

    int GetDataSourceType() const;
    void AddRef();
    int Release();
    int QueryInterface(u32 id, void **out);
    int GetFromDataID(const ObjectDataID &id);
    int LoadOnlyNameAndIDFromIndex(u32 index, int a);
};

#endif
