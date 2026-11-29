#ifndef GAME_SIMULATOR_CORE2_IFFSLOTDESCLIST_H
#define GAME_SIMULATOR_CORE2_IFFSLOTDESCLIST_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ObjectDataSlotDescList.h"

// Wii: IFFSlotDescList, a slot list read from an IFF file, kept in an eastl::vector.
class IFFSlotDescList : public ObjectDataSlotDescList {
public:
    eastl::vector<SlotDescriptor, eastl::allocator> mSlots; // 0x54
    s32 field_0x64; // 0x64  the reference count

    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    int GetDataSourceType() const;
    ~IFFSlotDescList();
    int GetNumSlots();
    SlotDescriptor *GetSlot(int i);
    s16 GetStringSetID() const;
    void SetStringSetID(int a);
    // Wii: the whole load; the slot list has no cheaper form.
    int LoadOnlyNameAndIDFromIndex(u32 index, int a);
};

#endif
