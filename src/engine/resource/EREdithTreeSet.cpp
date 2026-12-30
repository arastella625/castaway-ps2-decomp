#include "common/StringFunctions.h"
#include "game/simulator/objectdata/EdithTreeSet.h"

// SafeDelete is the key function, so the vtable is emitted here.
void EREdithTreeSet::SafeDelete()
{
    delete this;
}

const ETypeInfo *EREdithTreeSet::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EREdithTreeSet::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EREdithTreeSet::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EREdithTreeSet::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

// A tree set is never streamed: both are a debugger trap, as on Wii.
void EREdithTreeSet::Write(EStream &stream)
{
    asm volatile("break 1");
}

void EREdithTreeSet::Read(EStream &stream)
{
    asm volatile("break 1");
}

EStorable *EREdithTreeSet::New()
{
    return new EREdithTreeSet;
}

void EREdithTreeSet::Construct(EREdithTreeSet *object)
{
    new (object) EREdithTreeSet;
}

void EREdithTreeSet::Destruct(EREdithTreeSet *object)
{
    object->EREdithTreeSet::~EREdithTreeSet();
}

EREdithTreeSet::EREdithTreeSet() : mData(0), mEntries(0)
{
}

EREdithTreeSet::~EREdithTreeSet()
{
    Deallocate();
}

void EREdithTreeSet::Deallocate()
{
    _edithtreesetman.Free(mData);
    mData = 0;
    if (mEntries) {
        _edithtreesetman.Free(mEntries);
        mEntries = 0;
    }
}

BehaviorHeader *EREdithTreeSet::GetBehaviorTree(int id)
{
    if (mCount == 0)
        return 0;
    u32 low = 0;
    u32 high = mCount - 1;
    do {
        u32 middle = (low + high) >> 1;
        Entry *entry = &mEntries[middle];
        if (id == entry->mID)
            return entry->mTree;
        if (id < entry->mID)
            high = middle - 1;
        else
            low = middle + 1;
    } while (high >= low);
    return 0;
}

int EREdithTreeSet::GetTreeIDByIndex(int index)
{
    index--;
    if (index < 0 || index >= (int)mCount)
        return 0;
    return mEntries[index].mID;
}

int EREdithTreeSet::GetTreeIDByName(const char *name)
{
    for (u32 i = 0; i < mCount; i++) {
        if (stricmp(mEntries[i].mName, name) == 0)
            return mEntries[i].mID;
    }
    return 0;
}
