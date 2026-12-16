#ifndef ENGINE_RESOURCE_ERESPREFETCH_H
#define ENGINE_RESOURCE_ERESPREFETCH_H

#pragma interface

#include "common/types.h"
#include "base/ngc/EThread.h"
#include "base/core/EMsgQueue.h"

// Wii: EScratchBuffUser, what borrows the scratch buffer. Only the vptr is known on PS2:
// EResPrefetch's thread base starts 4 bytes in. The slot is a placeholder.
class EScratchBuffUser {
public:
    virtual bool CanReleaseBuffer();
};

// Wii: _scratchBuffMan, the scratch buffer's owner. EResPrefetch::Init reads the buffer's
// size from +0x10 on both builds.
class EScratchBuffMan {
public:
    u8 pad_0x0[0x10];
    u32 mSize; // 0x10

    void Init(); // 0x413498
};
extern EScratchBuffMan _scratchBuffMan; // 0x58E6F8

// Wii: EResPrefetch (engine/resource), the "Resource Prefetcher" thread, which reads ahead
// in block-sized pieces of the scratch buffer. Its Main and destructor have this-adjusting
// thunks on Wii (@8@), so it is an EThread as a second base. Offsets from Init.
class EResPrefetch : public EScratchBuffUser, public EThread {
public:
    u8 pad_0x28[0x44];
    EMsgQueue mQueue;   // 0x6C  Wii 0x388, 0x800 messages
    bool mStarted;      // 0xB0  Wii 0x3D4 (a byte there)
    u8 pad_0xb4[0x1C];
    u32 mBlockSize;     // 0xD0  Wii 0x3F4: EApp::GetPrefetchBlockSize
    u32 mBufferSize;    // 0xD4  Wii 0x3F8: the scratch buffer's size
    u32 mBlockCount;    // 0xD8  Wii 0x3FC: buffer size / block size, 0 with no block size

    bool Init();     // 0x452810
    void Shutdown(); // 0x4528E8
};

#endif
