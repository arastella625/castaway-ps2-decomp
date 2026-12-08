#ifndef GAME_SIMULATOR_CORE2_QUICKDATASLOTDESCLIST_H
#define GAME_SIMULATOR_CORE2_QUICKDATASLOTDESCLIST_H

#pragma interface

#include "common/types.h"
#include "common/Vector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ObjectDataSlotDescList.h"
#include "game/simulator/core2/ResFileData.h"

// Wii: QuickDataSlotDescList, a slot list read from quick data: the slots are an array made
// with new[], so the count sits in front of it (GetNumSlots).
class QuickDataSlotDescList : public ObjectDataSlotDescList {
public:
    SlotDescList mSlotList; // 0x54  copied from the file by LoadFromDataID
    s32 field_0x5c; // 0x5c  the reference count

    int QueryInterface(u32 id, void **out);
    bool LoadFromDataID(const ObjectDataID &id);
    int AddRef();
    int Release();
    int LoadFromIndex(u32 a, int b);
    int SaveDataByID(const ObjectDataID &a);
    int GetDataSourceType() const;
    int LoadOnlyNameAndIDFromIndex(u32 a, int b);
    ~QuickDataSlotDescList();
    int AddSlot(SlotDescriptor &a);
    int RemoveSlot(int a);
    int GetNumSlots();
    SlotDescriptor *GetSlot(int i);
    s16 GetStringSetID() const;
    void SetStringSetID(int a);
};

#endif
