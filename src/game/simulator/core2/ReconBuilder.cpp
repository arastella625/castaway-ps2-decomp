#include "common/ReconBuffer.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/utility/StackString.h"
#include "game/simulator/utility/StringSet.h"

// What a saved object starts with. Names ours.
struct ReconHeader {
    s8 mSwapped; // 0x0  Swizzle sets it: the bytes of each value are the other way round
    s8 field_0x1[3];
    int mVersion; // 0x4
    u32 mType;    // 0x8
};

// The game inlines both constructors and the destructor here.
inline ReconBuffer::ReconBuffer()
{
    mBuffer = 0;
    field_0x4 = 0;
    mPos = 0;
    field_0xc = kCount;
    mSwap = 0;
    field_0x14 = 0;
    mCompressed = 0;
    mStrings = 0;
    field_0x20 = 0;
    mBitCount = 0;
    mNextMark = 0;
}

inline ReconBuffer::ReconBuffer(void *data, int size, Mode mode, bool compressed)
{
    mBuffer = (u8 *)data;
    field_0x4 = size;
    mPos = 0;
    field_0xc = mode;
    mSwap = compressed;
    field_0x14 = 0;
    mCompressed = 0;
    mStrings = 0;
    field_0x20 = 0;
    mBitCount = 0;
    mNextMark = 0;
}

inline ReconBuffer::~ReconBuffer()
{
    if (IsWriting() && mStrings)
        mStrings->Save();
    StringSet::DestroyInstance(mStrings);
    mStrings = 0;
}

Memory::HandleNode *ReconBuilder::Compact(ReconObject *object, int version)
{
    int size;
    {
        ReconBuffer counter;
        object->DoStream(&counter, version);
        size = counter.mPos;
    }
    Memory::HandleNode *node = Memory::HAlloc(size + sizeof(ReconHeader));
    if (!node)
        return 0;
    ReconHeader *header = (ReconHeader *)node->mData;
    header->mSwapped = 0;
    header->field_0x1[0] = 0;
    header->field_0x1[1] = 0;
    header->field_0x1[2] = 0;
    header->mVersion = version;
    header->mType = object->GetType();
    ReconBuffer buffer(header + 1, size, ReconBuffer::kWrite, false);
    object->DoStream(&buffer, version);
    return node;
}

int ReconBuilder::Compact(ReconObject *object, int version, iResFile *file, s16 id)
{
    StackString<64> name;
    Memory::HandleNode *node = Compact(object, version);
    if (!node)
        return -1;
    file->Add(node, object->GetType(), id, name, true);
    int error = file->GetError();
    if (error) {
        Memory::HFree(node);
        return error;
    }
    file->Write(node);
    error = file->GetError();
    if (error) {
        file->Remove(node);
        return error;
    }
    return 0;
}

int ReconBuilder::Reconstitute(ReconObject *object, iResFile *file, s16 id, int *version)
{
    Memory::HandleNode *node = file->GetByID(object->GetType(), id, Swizzle);
    if (node) {
        Reconstitute(object, node, version);
        return 0;
    }
    return file->GetError();
}

void ReconBuilder::Reconstitute(ReconObject *object, Memory::HandleNode *node, int *version)
{
    ReconHeader *header = (ReconHeader *)node->mData;
    int swapped = header->mSwapped;
    int savedVersion = header->mVersion;
    object->GetType();
    ReconBuffer buffer(header + 1, Memory::HGetSize(node), ReconBuffer::kRead, swapped != 0);
    if (version)
        *version = savedVersion;
    object->DoStream(&buffer, savedVersion);
}
