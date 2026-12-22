#ifndef ENGINE_MANAGER_EAUDIOSAMPLEMANAGER_H
#define ENGINE_MANAGER_EAUDIOSAMPLEMANAGER_H

#pragma interface

#include "common/types.h"
#include "game/level/EResourceManager.h"

class EAHeap;
class EFile;
class EResource;

// Wii: AudioHeap, the heap samples load into.
EAHeap *AudioHeap(); // 0x3BD340

// Wii: EAudioSampleManager, the resource manager for sound samples. It adds two virtuals:
// EstimateSampleLength and a MakeSpace that hides the base's non-virtual one.
// PS2 vtable 0x503718. It is abstract, like the Wii's: Shutdown and AllocateAndLoadResource are
// pure in both builds' tables, and the platform class below fills them.
class EAudioSampleManager : public EResourceManager {
public:
    virtual ~EAudioSampleManager();                            // 0x4321C8
    virtual void Init(const char *name);                       // 0x410BB0
    virtual void Shutdown() = 0;
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);                // 0x431588
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags) = 0;
    virtual int EstimateSampleLength(u32 id);                  // 0x431590
    virtual int MakeSpace();
};

// A piece of sound memory, in a list by address. Name and fields ours, from InitSoundMemory.
struct ESoundMemoryBlock {
    ESoundMemoryBlock *mPrev; // 0x00
    ESoundMemoryBlock *mNext; // 0x04
    u32 field_0x8;            // 0x08
    u32 field_0xc;            // 0x0C
    u32 mAddress;             // 0x10

    ESoundMemoryBlock() : mPrev(0), mNext(0), field_0x8(0), field_0xc(0), mAddress(0) {}
    void *operator new(unsigned int size); // from the sample manager's heap
};

// The PS2 platform's sample manager (the Wii's is ENgcAudioSampleManager; the name is ours).
// PS2 vtable 0x5036A0, GetHeap in slot 7 and MakeSpace in 13 inherited. Its destructor stores
// the base's vtable (the store of its own is dead) and calls ~EResourceManager, as the base's does.
class EPS2AudioSampleManager : public EAudioSampleManager {
public:
    ESoundMemoryBlock *mFirstBlock; // 0xD38
    ESoundMemoryBlock *mSecondBlock; // 0xD3C
    int field_0xd40;                // 0xD40
    int field_0xd44;                // 0xD44

    virtual ~EPS2AudioSampleManager();                         // 0x4321F8
    virtual void Init(const char *name);                       // 0x432220
    virtual void Shutdown();                                   // 0x432300
    virtual bool CanCache(EResource *resource);                // 0x432328
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags); // 0x416888
    virtual int EstimateSampleLength(u32 id);                  // 0x432268
    void InitSoundMemory();                                    // 0x416C68  name ours
    // Reads a sample's header, 0 if it isn't there. Name ours.
    int ReadSampleHeader(u32 id, void *header);                // 0x4166C8
};

extern EAudioSampleManager *_pAudiosampleman; // 0x596FF0

#endif
