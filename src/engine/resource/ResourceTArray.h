#ifndef ENGINE_RESOURCE_RESOURCETARRAY_H
#define ENGINE_RESOURCE_RESOURCETARRAY_H

#include "base/core/TArray.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/ESoundEventManager.h"

// Wii: the allocators of the arrays inside resources. Each takes its blocks from the manager
// of its resource, so a resource and its arrays come out of one heap.
class TArrayERAnimAllocator {
public:
    static void *Allocate(unsigned long size) { return _animman.Alloc(size, 16); }
    static void Free(void *block) { _animman.Free(block); }
};

class TArrayERModelAllocator {
public:
    static void *Allocate(unsigned long size) { return _modelman.Alloc(size, 16); }
    static void Free(void *block) { _modelman.Free(block); }
};

class TArrayERCharacterAllocator {
public:
    static void *Allocate(unsigned long size) { return _characterman.Alloc(size, 16); }
    static void Free(void *block) { _characterman.Free(block); }
};

class TArrayERSoundEventAllocator {
public:
    static void *Allocate(unsigned long size) { return g_soundeventman.Alloc(size, 8); }
    static void Free(void *block) { g_soundeventman.Free(block); }
};

// Wii: SndEvtHitPatch, one of the samples a sound event picks from.
struct SndEvtHitPatch {
    int field_0x0; // 0x0
    u32 mSampleID; // 0x4  an _pAudiosampleman id (ERSoundEvent::AddRefSoundsEffects)

    SndEvtHitPatch() : field_0x0(0), mSampleID(0) {}
};
typedef TArray<SndEvtHitPatch, TArrayERSoundEventAllocator> SndEvtHit;

#endif
