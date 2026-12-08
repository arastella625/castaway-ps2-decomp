#include "game/simulator/core2/IFFSlotDescList.h"
#include "game/simulator/core2/iResFile.h"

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

// The resource's name is read into the list's own, then the slots.
bool IFFSlotDescList::LoadFromDataID(const ObjectDataID &id)
{
    mDataID = id;
    iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    Memory::HandleNode *node = file->GetByID(0x534c4f54, id.GetResourceID(), 0);
    if (node == 0)
        return 0;
    file->GetName(node, *(StringBuffer *)mResourceName);
    return ReconLoadVector(mSlots, file, 0x534c4f54, id.GetResourceID(), 0) == 0;
}

// The index-th 'SLOT' resource of the namespace's file; its ID becomes the list's. Wii then
// unlocks the handle (Memory::HUnlock), which PS2 does not call.
int IFFSlotDescList::LoadFromIndex(u32 file, int index)
{
    iResFile *resFile = GetObjectFolder()->GetFileByID(file);
    Memory::HandleNode *node = resFile->GetByIndex(0x534c4f54, index, 0);
    if (node == 0)
        return 0;
    resFile->GetName(node, *(StringBuffer *)mResourceName);
    s16 id;
    resFile->GetID(node, &id);
    mDataID.SetNamespaceID(file);
    mDataID.SetResourceID(id);
    return ReconLoadVector(mSlots, resFile, 0x534c4f54, id, 0) == 0;
}

int IFFSlotDescList::AddSlot(SlotDescriptor &slot)
{
    mSlots.push_back(slot);
    return 1;
}

int IFFSlotDescList::RemoveSlot(int index)
{
    if (index < 0 || index >= GetNumSlots())
        return 0;
    mSlots.erase(mSlots.begin() + index);
    return 1;
}