#include "game/simulator/core2/IFFSlotDescList.h"

int IFFSlotDescList::GetStringSetID() const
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

void IFFSlotDescList::AddRef()
{
    field_0x64++;
}

int IFFSlotDescList::GetNumSlots()
{
    return mSlots.size();
}

SlotDescriptor *IFFSlotDescList::GetSlot(int i)
{
    return &mSlots[i];
}
