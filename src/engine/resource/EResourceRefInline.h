#ifndef ENGINE_RESOURCE_ERESOURCEREFINLINE_H
#define ENGINE_RESOURCE_ERESOURCEREFINLINE_H

// EResource::DelRef as an inline, for the files where the game inlines it
// (REffectsEmitter::DelRefSubResources at 0x4569D0 and others in engine/resource).
// engine/resource/EResource.cpp keeps the out-of-line copy and does not include this.
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"

inline void EResource::DelRef()
{
    if (mManager) {
        mManager->DelRef(this, 1);
    } else {
        mRefCount--;
        if (GetRefCount() == 0) {
            SafeDelete();
        }
    }
}

#endif
