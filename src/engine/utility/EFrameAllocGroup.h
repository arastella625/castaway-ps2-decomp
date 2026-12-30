#ifndef ENGINE_UTILITY_EFRAMEALLOCGROUP_H
#define ENGINE_UTILITY_EFRAMEALLOCGROUP_H

#pragma interface

#include "base/core/EAllocGroup.h"
#include "base/core/EGlobalManager.h"

// Wii: EFrameAllocGroup, memory that lasts two frames: Update swaps the two groups and empties
// the one it is about to fill. PS2 vtable 0x506660.
class EFrameAllocGroup : public EGlobalManagerClient {
public:
    EAllocGroup mGroups[2]; // 0x04
    u32 mCurrent;           // 0x34

    EFrameAllocGroup();
    virtual ~EFrameAllocGroup();    // 0x463588
    virtual void ManagedShutdown(); // 0x463648

    void Update(); // 0x463678

    // From this frame's group. Name ours; inlined in EAnimController::AllocateNodeMatrices.
    void *Alloc(u32 size, int alignment) { return mGroups[mCurrent].Alloc(size, alignment); }
};

extern EFrameAllocGroup _frag; // 0x5A86C8

#endif
