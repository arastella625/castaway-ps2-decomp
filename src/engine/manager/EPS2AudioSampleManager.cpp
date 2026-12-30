#include "engine/manager/EAudioSampleManager.h"
#include "game/level/EResource.h"

// ~EPS2AudioSampleManager inlines this; EAudioSampleManager.cpp has the copy at 0x4321C8.
inline EAudioSampleManager::~EAudioSampleManager()
{
}

EPS2AudioSampleManager::~EPS2AudioSampleManager()
{
}

inline void *ESoundMemoryBlock::operator new(unsigned int size)
{
    return _pAudiosampleman->Alloc(size, 8);
}

// The blocks start with three that bound the samples' part of the 2 MB: 0x25040 to 0x1FFFC0.
void EPS2AudioSampleManager::InitSoundMemory()
{
    ESoundMemoryBlock *first = mFirstBlock = new ESoundMemoryBlock;
    ESoundMemoryBlock *second = mSecondBlock = new ESoundMemoryBlock;
    ESoundMemoryBlock *last = new ESoundMemoryBlock;
    first->mPrev = 0;
    first->mNext = second;
    first->mAddress = 0x5000;
    first->field_0xc = 0;
    first->field_0x8 = 0;
    second->mPrev = first;
    second->mNext = last;
    second->mAddress = 0x25040;
    second->field_0xc = 0;
    second->field_0x8 = 0;
    last->mPrev = second;
    last->mNext = 0;
    last->field_0xc = 0;
    last->field_0x8 = 0;
    last->mAddress = 0x1FFFC0;
}

void EPS2AudioSampleManager::Init(const char *name)
{
    field_0xd44 = 0;
    field_0xd40 = 0;
    InitSoundMemory();
    EAudioSampleManager::Init(name);
}

// What ReadSampleHeader fills. Name and fields ours, from EstimateSampleLength.
struct ESampleHeader {
    u32 field_0x0[3]; // 0x00
    u32 mSize;        // 0x0C  in bytes of 4-bit ADPCM
    u32 mRate;        // 0x10  samples a second
    u32 field_0x14[7];
    u8 field_0x30;    // 0x30
    u8 pad_0x31[0xf];
};

// In milliseconds: 16 bytes of ADPCM hold 28 samples, so 1.75 a byte.
int EPS2AudioSampleManager::EstimateSampleLength(u32 id)
{
    ESampleHeader header;
    if (!ReadSampleHeader(id, &header))
        return -1;
    return (u32)(int)((f32)header.mSize * 1750.0f) / header.mRate;
}

void EPS2AudioSampleManager::Shutdown()
{
    EResourceManager::Shutdown();
}

// A loaded sample, as far as CanCache reads it. Name ours.
struct ESampleResource : public EResource {
    ESoundMemoryBlock *mBlock; // 0x14
};

bool EPS2AudioSampleManager::CanCache(EResource *resource)
{
    if (resource && ((ESampleResource *)resource)->mBlock->field_0x8 == 0x5000)
        return false;
    return true;
}

static inline u8 *GetIds(EResourceManager::ResourceIndex *index)
{
    int start = 4;
    if (!index->mCount)
        start = 0x14;
    return (u8 *)index + start;
}

// Whether the archive's index holds sample headers: a word for each id (its low 24 bits the
// sample's size, bits 24 to 30 the header's number), then the headers.
static inline bool HasHeaders(EResourceManager::ResourceIndex *index)
{
    return index->mCount ? false : index->mExtraSize != 0;
}

int EPS2AudioSampleManager::ReadSampleHeader(u32 id, void *header)
{
    int index;
    if (!field_0x48 || !HasHeaders(field_0x48) || (index = GetIdIndex(id)) == -1)
        return 0;
    u8 *extra = GetIds(field_0x48) + GetIdCount() * 12 + index * field_0x48->mExtraSize;
    u32 word = *(u32 *)extra;
    u32 number = (word >> 24) & 0x7F;
    u32 size = word & 0xFFFFFF;
    u8 *headers = GetIds(field_0x48) + GetIdCount() * 12;
    headers += GetIdCount() * field_0x48->mExtraSize;
    *(ESampleHeader *)header = ((ESampleHeader *)headers)[number];
    ((ESampleHeader *)header)->mSize = size;
    ((ESampleHeader *)header)->field_0x30 = 0;
    return 1;
}
