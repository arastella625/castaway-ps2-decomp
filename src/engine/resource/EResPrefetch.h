#ifndef ENGINE_RESOURCE_ERESPREFETCH_H
#define ENGINE_RESOURCE_ERESPREFETCH_H

#pragma interface

#include "common/types.h"
#include "base/ngc/EThread.h"
#include "base/core/EMsgQueue.h"
#include "engine/resource/EResPrefetchFile.h"

// Wii: EScratchBuffUser, what borrows the scratch buffer. EResPrefetch's thread base starts 4
// bytes in, so it is a vptr alone. EScratchBuffMan calls slots 2 and 3 (both builds); our names.
class EScratchBuffUser {
public:
    virtual ~EScratchBuffUser() {} // 0x457ED0, inlined into ~EResPrefetch
    virtual void ScratchBufferCallback(void *buffer, int event);
    virtual void ScratchBufferReleased(EScratchBuffUser *user);
};

// Wii: _scratchBuffMan, the scratch buffer's owner. EResPrefetch::Init reads the buffer's
// size from +0x10 on both builds.
class EScratchBuffMan {
public:
    const char *mName;       // 0x00  the holder's name
    int mRequested;          // 0x04  the size it asked for
    EScratchBuffUser *mUser; // 0x08  the holder, 0 when the buffer is free
    void *mBuffer;           // 0x0C
    u32 mSize;               // 0x10

    void Init(); // 0x413498
    void TryAcquireBuffer(EScratchBuffUser *user, const char *name, int size); // 0x413510
    bool ReleaseBuffer(EScratchBuffUser *user);                                // 0x4135C8
    // Name ours; EResPrefetch::Reset inlines it.
    void ReleaseIfHeld(EScratchBuffUser *user)
    {
        if (user == mUser)
            ReleaseBuffer(user);
    }
};
extern EScratchBuffMan _scratchBuffMan; // 0x58E6F8

// What EResPrefetch's queue carries. Name ours, and the fields'; the types' are from their use.
struct EResPrefetchCommand {
    int mType;        // 0x00  2 releases mDone (Flush), 3 ends the thread (TerminateThread)
    u32 field_0x4;    // 0x04  ~0 in Flush's
    u32 field_0x8;    // 0x08
    u32 field_0xc;    // 0x0C
    class ESemaphore *mDone; // 0x10
};

// Wii: EResPrefetch (engine/resource), the "Resource Prefetcher" thread, which reads ahead
// in block-sized pieces of the scratch buffer. Its Main and destructor have this-adjusting
// thunks on Wii (@8@), so it is an EThread as a second base. Offsets from Init.
class EResPrefetch : public EScratchBuffUser, public EThread {
public:
    EResPrefetchFile mFile; // 0x28
    EMsgQueue mQueue;   // 0x6C  Wii 0x388, 0x800 messages
    bool mStarted;      // 0xB0  Wii 0x3D4 (a byte there)
    u32 field_0xb4;     // 0xB4  Reset clears these seven and the five from 0xDC
    u32 field_0xb8;     // 0xB8
    u32 field_0xbc;     // 0xBC
    u32 field_0xc0;     // 0xC0
    u32 field_0xc4;     // 0xC4
    u32 field_0xc8;     // 0xC8
    u32 field_0xcc;     // 0xCC
    u32 mBlockSize;     // 0xD0  Wii 0x3F4: EApp::GetPrefetchBlockSize
    u32 mBufferSize;    // 0xD4  Wii 0x3F8: the scratch buffer's size
    u32 mBlockCount;    // 0xD8  Wii 0x3FC: buffer size / block size, 0 with no block size

    u32 field_0xdc;     // 0xDC
    void *mBuffer;      // 0xE0  the scratch buffer, while it is held
    void *field_0xe4;   // 0xE4  set to the same address
    u32 field_0xe8;     // 0xE8
    int field_0xec;     // 0xEC  not 0 while a command is being worked on

    virtual ~EResPrefetch();                                    // 0x452728
    virtual void ScratchBufferCallback(void *buffer, int event); // 0x452938
    virtual void ScratchBufferReleased(EScratchBuffUser *user); // 0x452948
    virtual bool HasQueuedCommand(); // 0x452688  the name list's "EResource::Construct". Name ours
    virtual void TerminateThread();  // 0x4527D0
    virtual void Main();             // EThread's slot, in the secondary table

    void Reset();    // 0x4526C0  name ours; ScratchBufferReleased inlines it
    void Flush();    // 0x4529B8
    bool Init();     // 0x452810
    void Shutdown(); // 0x4528E8
};

#endif
