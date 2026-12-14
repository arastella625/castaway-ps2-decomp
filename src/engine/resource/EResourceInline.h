#ifndef ENGINE_RESOURCE_ERESOURCEINLINE_H
#define ENGINE_RESOURCE_ERESOURCEINLINE_H

// EResource's destructor as an inline, for the files where the game inlines it into a
// subclass's destructor (ERTexture's at 0x456080 has the manager call in its body).
// engine/resource/EResource.cpp keeps the out-of-line copy and does not include this.
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"

inline EResource::~EResource()
{
    if (mManager) {
        mManager->ResourceDestructing(this);
    }
}

#endif
