#ifndef GAME_SIMULATOR_CORE_ANIMTABLE_H
#define GAME_SIMULATOR_CORE_ANIMTABLE_H

#include "common/types.h"

// Wii: AnimTable, a selector's animation list (ObjSelector keeps eight). Only what the PS2
// code here proves: the destructor is the vtable's first slot.
class AnimTable {
public:
    virtual ~AnimTable();
    // Our name: reads the list from an object file; not 0 when that fails.
    virtual int Load(u32 namespaceID, int id);
    virtual void Slot2();
    // Our name: the clip at an index, null for none (GetStdAnimRef).
    virtual const class AnimRef *GetEntry(int index);
    virtual void Slot4();
    virtual int GetCount(); // how many clips (GetAnimRefByIndex). Name ours

    // Wii: DestroyInstance, inlined on PS2 (ObjectFolder::DeleteSelectorAnimLists).
    static AnimTable *CreateInstance(); // 0x245F08  Wii's name
    // The same function where the game calls it.
    static void DestroyInstanceOutOfLine(AnimTable *table); // 0x245F30
    static void DestroyInstance(AnimTable *table) { delete table; }
};

#endif
