#ifndef ENGINE_MANAGER_EAUDIOSTREAMMANAGER_H
#define ENGINE_MANAGER_EAUDIOSTREAMMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EAudioStreamManager (engine/manager). PS2 vtable 0x501C28.
class EAudioStreamManager : public EResourceManager {
public:
    virtual ~EAudioStreamManager();                                             // 0x410C30
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags); // 0x410CF8
};
extern EAudioStreamManager _audiostreamman; // 0x586298

#endif
