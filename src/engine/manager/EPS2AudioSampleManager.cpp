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
    u32 field_0x14[11];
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
