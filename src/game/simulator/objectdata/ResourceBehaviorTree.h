#ifndef GAME_SIMULATOR_OBJECTDATA_RESOURCEBEHAVIORTREE_H
#define GAME_SIMULATOR_OBJECTDATA_RESOURCEBEHAVIORTREE_H

#include "common/types.h"
#include "base/core/FastAllocPool.h"

class ObjectDataID;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class ResourceBehaviorTree {
public:
    u8 pad_0x0[0x64];
    s32 field_0x64; // 0x64

    int GetDataSourceType() const;
    int SaveDataByID(const ObjectDataID &a);
    void AddRef();
    int Release();
    int QueryInterface(u32 id, void **out);
    int LoadOnlyNameAndIDFromIndex(u32 index, int a);

    // Trees of this class's size come from g_poolResourceBehaviorTree, the rest from the heap.
    static void *operator new(unsigned int size);
    static void operator delete(void *block);
};

// Wii: g_poolResourceBehaviorTree, the pool the trees are allocated from.
extern FastAllocPool g_poolResourceBehaviorTree;

#endif
