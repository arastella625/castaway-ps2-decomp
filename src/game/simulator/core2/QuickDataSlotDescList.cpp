#include "game/simulator/core2/QuickDataSlotDescList.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

int QuickDataSlotDescList::AddSlot(SlotDescriptor &a)
{
    return 0;
}

int QuickDataSlotDescList::RemoveSlot(int a)
{
    return 0;
}

s16 QuickDataSlotDescList::GetStringSetID() const
{
    return 0;
}

void QuickDataSlotDescList::SetStringSetID(int a)
{
}

int QuickDataSlotDescList::SaveDataByID(const ObjectDataID &a)
{
    return 0;
}

int QuickDataSlotDescList::GetDataSourceType() const
{
    return 1;
}

int QuickDataSlotDescList::LoadOnlyNameAndIDFromIndex(u32 a, int b)
{
    return 0;
}

int QuickDataSlotDescList::AddRef()
{
    return ++field_0x5c;
}

int QuickDataSlotDescList::GetNumSlots()
{
    return mSlotList.mSlots.size();
}

SlotDescriptor *QuickDataSlotDescList::GetSlot(int i)
{
    return &mSlotList.mSlots[i];
}

int QuickDataSlotDescList::QueryInterface(u32 id, void **out)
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

int QuickDataSlotDescList::Release()
{
    if (--field_0x5c != 0)
        return field_0x5c;
    delete this;
    return 0;
}

QuickDataSlotDescList::~QuickDataSlotDescList()
{
}

bool QuickDataSlotDescList::LoadFromDataID(const ObjectDataID &id)
{
    mDataID = id;
    ResFileData *data = GetObjectFolder()->GetFileByID(id.GetNamespaceID())->GetResFileData();
    const SlotDescList *found =
        FindRes<const SlotDescList>(data->mSlotLists.begin(), data->mSlotLists.end(), id.GetResourceID());
    if (found) {
        mSlotList = *found;
        return 1;
    }
    return 0;
}

// The index counts from 1.
int QuickDataSlotDescList::LoadFromIndex(u32 file, int index)
{
    ResFileData *data = GetObjectFolder()->GetFileByID(file)->GetResFileData();
    if (index < 1 || index > data->mSlotLists.size())
        return 0;
    mDataID.SetNamespaceID(file);
    index--;
    mDataID.SetResourceID(data->mSlotLists[index].mID);
    mSlotList = data->mSlotLists[index];
    return 1;
}
