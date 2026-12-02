#ifndef GAME_SIMULATOR_CORE2_IFFSLOTDESCLIST_H
#define GAME_SIMULATOR_CORE2_IFFSLOTDESCLIST_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ObjectDataSlotDescList.h"
#include "game/simulator/objectdata/XObjLang.h"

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
    // 1 when the slots were written to the namespace's file as an 'SLOT' resource.
    int SaveDataByID(const ObjectDataID &id);
    bool LoadFromDataID(const ObjectDataID &id);
    int LoadFromIndex(u32 file, int index);
    int AddSlot(SlotDescriptor &slot);
    int RemoveSlot(int index);
};

namespace eastl {
// A class type: see erase_by_copy (IFFSlotDescList::RemoveSlot).
template <>
inline SlotDescriptor *vector<SlotDescriptor, allocator>::erase(SlotDescriptor *position)
{
    return erase_by_copy(*this, position);
}
}

class iResFile;

// Wii: ReconSaveVector<T>, writes a vector as one resource of a file (0x1E61D8 for slots).
// Wii: ReconLoadVector<T>, reads it back (0x1E60E0 for slots).
template <class T>
int ReconLoadVector(eastl::vector<T, eastl::allocator> &v, iResFile *file, int type, s16 id, int *a);

template <class T>
int ReconSaveVector(eastl::vector<T, eastl::allocator> &v, iResFile *file, int type, s16 id, int a);

#endif
