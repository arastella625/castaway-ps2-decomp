#ifndef GAME_SIMULATOR_CORE_ANIMTABLE_H
#define GAME_SIMULATOR_CORE_ANIMTABLE_H

#include "common/types.h"

// Wii: AnimTable, a selector's animation list (ObjSelector keeps eight). Only what the PS2
// code here proves: the destructor is the vtable's first slot.
class AnimTable {
public:
    virtual ~AnimTable();

    // Wii: DestroyInstance, inlined on PS2 (ObjectFolder::DeleteSelectorAnimLists).
    static void DestroyInstance(AnimTable *table) { delete table; }
};

#endif
