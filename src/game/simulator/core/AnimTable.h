#ifndef GAME_SIMULATOR_CORE_ANIMTABLE_H
#define GAME_SIMULATOR_CORE_ANIMTABLE_H

#include "common/types.h"

// Wii: AnimTable, a selector's animation list (ObjSelector keeps eight). Only what the PS2
// code here proves: the destructor is the vtable's first slot.
class AnimTable {
public:
    virtual ~AnimTable();
    virtual int Initialize(u32 namespaceID, int listID); // -1 for no such list (GetAnimRefByIndex). Name ours
    virtual void Slot2();
    // Our name: the clip at an index, null for none (GetStdAnimRef).
    virtual const class AnimRef *GetEntry(int index);
    virtual void Slot4();
    virtual int GetCount(); // how many clips (GetAnimRefByIndex). Name ours

    // Wii: DestroyInstance, inlined on PS2 (ObjectFolder::DeleteSelectorAnimLists).
    // Out of line at 0x245F30, which GetAnimRefByIndex calls.
    static void DestroyInstanceOutOfLine(AnimTable *table);
    static AnimTable *CreateInstance(); // 0x245F08
    static void DestroyInstance(AnimTable *table) { delete table; }
};

#endif
