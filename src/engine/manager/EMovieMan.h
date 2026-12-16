#ifndef ENGINE_MANAGER_EMOVIEMAN_H
#define ENGINE_MANAGER_EMOVIEMAN_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: EMovieMan (engine/manager), the resource manager for movies. PS2 vtable 0x5017E0.
class EMovieMan : public EResourceManager {
public:
    u32 mBufferSize; // 0xD38  handed to each ERMovie

    virtual ~EMovieMan();                                                       // 0x411D28
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags); // 0x411DF0
};
extern EMovieMan _movieman; // 0x58CC78

#endif
