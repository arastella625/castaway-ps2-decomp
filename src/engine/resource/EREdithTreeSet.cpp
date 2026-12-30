#include "common/StringFunctions.h"
#include "game/simulator/objectdata/EdithTreeSet.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "common/eastl.h"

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

// Wii's name: qsort's comparison, by tree ID.
int IffMapCompare(const void *a, const void *b)
{
    int first = *(const int *)a;
    int second = *(const int *)b;
    if (first < second)
        return -1;
    return second < first;
}

// One resource in an IFF file, whose numbers are big-endian. The name and the body are left where
// they are. Name ours.
struct IffResource {
    char mType[4];
    int mSize; // of the whole resource, its header too
    u16 mID;
    char *mName;
    u8 *mBody;

    IffResource(u8 *data)
    {
        mType[0] = data[0];
        mType[1] = data[1];
        mType[2] = data[2];
        mType[3] = data[3];
        mSize = (data[4] << 24) | (data[5] << 16) | (data[6] << 8) | data[7];
        mID = (data[8] << 8) | data[9];
        mName = (char *)data + 0xC;
        mBody = data + 0x4C;
    }
};

// What the file starts with when it has no EDataHeader. Name ours.
struct RawTreeHeader {
    u32 mTag;
    u32 field_0x4[3];
    u32 mSize;
};

// An IFF file of behaviour trees, behind an EDataHeader ('EDTH' version 3) or behind a name.
void EREdithTreeSet::Load(EFile *file, u32 id)
{
    _edithtreesetman.Free(mData);
    mData = 0;
    if (mEntries) {
        _edithtreesetman.Free(mEntries);
        mEntries = 0;
    }
    EDataHeader header;
    if (header.Read(*file, 0x45445448, 3, 3)) {
        header.GetName();
        field_0x10_a = header.field_0x10;
        mData = _edithtreesetman.Alloc(header.field_0x10, 8);
        file->Read(mData, header.field_0x10);
    } else {
        RawTreeHeader raw;
        file->Read(&raw, sizeof(raw));
        if (raw.mTag != 0x20464649) {
            char *block = (char *)MainHeap()->MallocWrapper(raw.mSize, 0);
            file->Read(block, raw.mSize);
            int name = strlen(block) + 1;
            int size = raw.mSize - name;
            char *trees = block + name;
            field_0x10_a = size;
            mData = _edithtreesetman.Alloc(size, 8);
            memcpy(mData, trees, size);
            header.field_0x10 = size;
            MainHeap()->Free(block);
        }
    }
    int left = header.field_0x10;
    u8 *data = (u8 *)mData;
    left -= 0x40;
    data += 0x40;
    mCount = 0;
    while (left >= 0x4C) {
        IffResource resource(data);
        if (strncmp(resource.mType, "BHAV", 4) == 0)
            mCount++;
        left -= resource.mSize;
        data += resource.mSize;
    }
    if (mCount) {
        mEntries = (Entry *)_edithtreesetman.Alloc(mCount * sizeof(Entry), 8);
        left = header.field_0x10;
        data = (u8 *)mData;
        left -= 0x40;
        data += 0x40;
        int entry = 0;
        while (left >= 0x4C) {
            IffResource resource(data);
            if (strncmp(resource.mType, "BHAV", 4) == 0) {
                mEntries[entry].mID = resource.mID;
                strlwr(resource.mName);
                mEntries[entry].mName = resource.mName;
                mEntries[entry].mTree = (BehaviorHeader *)resource.mBody;
                entry++;
            }
            left -= resource.mSize;
            data += resource.mSize;
        }
        qsort(mEntries, mCount, sizeof(Entry), IffMapCompare);
    }
}
