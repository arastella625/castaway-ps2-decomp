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
// PS2 vtable 0x5036A0 (GetHeap in slot 7, MakeSpace in 13).
class EAudioSampleManager : public EResourceManager {
public:
    virtual ~EAudioSampleManager();                            // 0x4321F8
    virtual void Init(const char *name);                       // 0x432220
    virtual void Shutdown();                                   // 0x432300
    virtual EAHeap *GetHeap();
    virtual bool CanCache(EResource *resource);                // 0x432328
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags); // 0x416888
    virtual int EstimateSampleLength(u32 id);                  // 0x432268
    virtual int MakeSpace();
};

extern EAudioSampleManager *_pAudiosampleman; // 0x596FF0

#endif
