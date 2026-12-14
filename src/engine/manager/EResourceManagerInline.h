#ifndef ENGINE_MANAGER_ERESOURCEMANAGERINLINE_H
#define ENGINE_MANAGER_ERESOURCEMANAGERINLINE_H

// EResourceManager's destructor as an inline, for the managers whose destructors inline it
// (ECharacterManager's at 0x410F20 has the Shutdown call and every member's destructor in
// its body). engine/manager/EResourceManager.cpp keeps the out-of-line copy and does not
// include this.
#include "base/core/EThreadMutexInline.h"
#include "game/level/EResourceManager.h"

inline EResourceManager::~EResourceManager()
{
    if (field_0x44) {
        EResourceManager::Shutdown();
    }
}

#endif
