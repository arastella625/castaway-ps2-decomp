#include "game/simulator/objectdata/TreeTableQuickData.h"
#include "game/simulator/objectdata/ObjectDataIDInline.h"

int TreeTableQuickData::LoadFromIndex(u32 a, int b)
{
    return 0;
}

int TreeTableQuickData::GetResourceName(StringBuffer &a) const
{
    return 0;
}

int TreeTableQuickData::SetResourceName(const StringBuffer &a)
{
    return 0;
}

int TreeTableQuickData::LoadOnlyNameAndIDFromIndex(u32 a, int b)
{
    return 0;
}

void TreeTableQuickData::SwapEntries(int a, int b)
{
}

int TreeTableQuickData::GetNthEntry(int a)
{
    return 0;
}

int TreeTableQuickData::GetEntryByIndex(int a)
{
    return 0;
}

int TreeTableQuickData::GetNthOrderedEntry(int a)
{
    return 0;
}

void TreeTableQuickData::SetName(const StringBuffer &a)
{
}

bool TreeTableQuickData::AreOrderIndicesValid() const
{
    return true;
}

int TreeTableQuickData::GetIsTuned() const
{
    return 0;
}

void TreeTableQuickData::SetIsTuned(bool a)
{
}

int TreeTableQuickData::AddEntry(s16 a, s16 b)
{
    return 0;
}

int TreeTableQuickData::RemoveEntry(const ITreeTableEntry *a)
{
    return 0;
}

void TreeTableQuickData::SetPrefixCheckTreeID(s16 a)
{
}

int TreeTableQuickData::SaveDataByID(const ObjectDataID &a)
{
    return 0;
}

int TreeTableQuickData::GetDataSourceType() const
{
    return 1;
}

int TreeTableQuickData::AddRef()
{
    return ++field_0x20;
}

s16 TreeTableQuickData::GetID() const
{
    if (!field_0x4)
        return 0;
    return field_0x4->mID;
}

int TreeTableQuickData::CountMotiveAds() const
{
    if (field_0x4)
        return field_0x4->mNumMotiveAds;
    return 0;
}

int TreeTableQuickData::CountEntries() const
{
    if (field_0x4)
        return field_0x4->CountEntries();
    return 0;
}

s16 TreeTableQuickData::GetPrefixCheckTreeID() const
{
    if (!field_0x4)
        return 0;
    return field_0x4->mPrefixCheckTreeID;
}

// Wii calls ObjectDataID's copy constructor; in this unit it is inlined.
ObjectDataID TreeTableQuickData::GetDataID() const
{
    return mID;
}

int TreeTableQuickData::Save()
{
    return -45;
}

int TreeTableQuickData::Save(u32 file, s16 id)
{
    return -45;
}


int TreeTableQuickData::Load(u32 file, s16 id)
{
    ObjectDataID dataID(file, id);
    if (LoadFromDataID(dataID))
        return 0;
    return -50;
}

ITreeTableEntry *TreeTableQuickData::GetEntryByIndex(int index) const
{
    if (GetImplementation() == 0)
        return 0;
    int i = GetImplementation()->GetIndexOfResource(index);
    return GetNthEntry(i);
}

ITreeTableEntry *TreeTableQuickData::GetEntryByTreeID(s16 tree, s16 index) const
{
    if (GetImplementation() == 0)
        return 0;
    int i = GetImplementation()->GetIndexByTreeID(tree, index);
    return GetNthEntry(i);
}

ITreeTableEntry *TreeTableQuickData::GetNthOrderedEntry(int n) const
{
    if (GetImplementation() == 0)
        return 0;
    int i = GetImplementation()->GetIndexOfNthOrderedEntry(n);
    return GetNthEntry(i);
}

int TreeTableQuickData::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x6bf32230:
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

int TreeTableQuickData::Release()
{
    if (--field_0x20 != 0)
        return field_0x20;
    delete this;
    return 0;
}

// The entry objects are made on first use and kept, one per entry of the loaded table.
ITreeTableEntry *TreeTableQuickData::GetNthEntry(int n) const
{
    if (GetImplementation() == 0)
        return 0;
    if (n < 0 || n >= (int)mEntryCache.size())
        return 0;
    if ((TreeTableEntryQuickData *)mEntryCache[n] != 0)
        return mEntryCache[n];
    const TreeTableEntry *entry = GetImplementation()->GetNthEntry(n);
    if (entry == 0)
        return 0;
    TreeTableEntryQuickData *quick = new TreeTableEntryQuickData(entry);
    ((TreeTableQuickData *)this)->mEntryCache[n] = quick; // a cache: the lookup is const
    return quick;
}

TreeTableQuickData::TreeTableQuickData()
    : field_0x4(0), mEntryCache(eastl::allocator()), mID(0, 0), field_0x20(0)
{
}

// The cached entries are released twice over: by clear, then by the vector's own destructor
// over what is left, which is nothing.
TreeTableQuickData::~TreeTableQuickData()
{
    field_0x4 = 0;
    mEntryCache.clear();
}
