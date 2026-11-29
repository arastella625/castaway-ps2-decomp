#include "game/simulator/core2/IFFSlotDescList.h"

s16 IFFSlotDescList::GetStringSetID() const
{
    return 0;
}

void IFFSlotDescList::SetStringSetID(int a)
{
}

int IFFSlotDescList::GetDataSourceType() const
{
    return 2;
}

int IFFSlotDescList::AddRef()
{
    return ++field_0x64;
}

int IFFSlotDescList::GetNumSlots()
{
    return mSlots.size();
}

SlotDescriptor *IFFSlotDescList::GetSlot(int i)
{
    return &mSlots[i];
}

int IFFSlotDescList::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x2c030753:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int IFFSlotDescList::Release()
{
    if (--field_0x64 != 0)
        return field_0x64;
    delete this;
    return 0;
}

IFFSlotDescList::~IFFSlotDescList()
{
}

int IFFSlotDescList::LoadOnlyNameAndIDFromIndex(u32 index, int a)
{
    return LoadFromIndex(index, a);
}

int IFFSlotDescList::SaveDataByID(const ObjectDataID &id)
{
    iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    return ReconSaveVector(mSlots, file, 0x534c4f54, (s16)id.GetResourceID(), 0) == 0;
}
