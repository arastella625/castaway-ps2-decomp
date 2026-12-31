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

// Wii: EPrefetchMsg, what EResPrefetch's queue carries. The fields' names are ours.
struct EPrefetchMsg {
    // 0x00  0 resets, 1 starts a resource, 2 waits for it and releases mDone (Flush), 3 ends the
    // thread (TerminateThread)
    int mType;
    u32 mResourceID;  // 0x04  ~0 in Flush's
    u32 field_0x8;    // 0x08
    class EResourceManager *mManager; // 0x0C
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
    // The names from here on are ours, from LoadAnotherBlock and DoBegin. Reset clears the first
    // seven and the five from 0xDC.
    class EResourceManager *mManager; // 0xB4  whose resource is being read
    u32 mResourceID;    // 0xB8
    u32 mPosition;      // 0xBC  where in the manager's file the next block is
    u32 mSize;          // 0xC0
    u32 mStart;         // 0xC4  where the resource starts
    u32 mWholeBlocks;   // 0xC8
    u32 mLastSize;      // 0xCC  what is left after them
    u32 mBlockSize;     // 0xD0  Wii 0x3F4: EApp::GetPrefetchBlockSize
    u32 mBufferSize;    // 0xD4  Wii 0x3F8: the scratch buffer's size
    u32 mBlockCount;    // 0xD8  Wii 0x3FC: buffer size / block size, 0 with no block size
    u32 mBlocksRead;    // 0xDC
    u8 *mBuffer;        // 0xE0  where the next block goes
    void *mBufferStart; // 0xE4  the scratch buffer, while it is held
    f32 mProgress;      // 0xE8  0 to 1
    bool mBusy;         // 0xEC  while there is more to read

    virtual ~EResPrefetch();                                    // 0x452728
    virtual void ScratchBufferCallback(void *buffer, int event); // 0x452938
    virtual void ScratchBufferReleased(EScratchBuffUser *user); // 0x452948
    virtual bool HasQueuedCommand(); // 0x452688  the name list's "EResource::Construct". Name ours
    virtual void TerminateThread();  // 0x4527D0
    virtual void Main();             // EThread's slot, in the secondary table

    void DoBegin(EPrefetchMsg *message); // Wii's name, inlined in Main
    void LoadAnotherBlock();             // 0x43F990  Wii's name
    void Reset();    // 0x4526C0  name ours; ScratchBufferReleased inlines it
    void Flush();    // 0x4529B8
    bool Init();     // 0x452810
    void Shutdown(); // 0x4528E8
};

#endif
