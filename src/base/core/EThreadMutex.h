#ifndef BASE_CORE_ETHREADMUTEX_H
#define BASE_CORE_ETHREADMUTEX_H

#pragma interface

#include "common/types.h"
#include "base/core/ESyncObject.h"
#include "base/ngc/ESemaphore.h"

// Wii: EMutex, a lock made of one semaphore of count 1. PS2 vtable 0x4FE500, stored by its
// destructor (0x3DC908); 0x18 bytes, the Wii's 0x1C less the semaphore's extra word. The
// static-destructor stub at 0x3C0018 runs this destructor on a static EMutex (0x52E940),
// most likely EAHeap::WarnHeapFull's warnHeapFullMutex as on Wii.
class EMutex : public ESyncObject {
public:
    ESemaphore mSem; // 0x04

    EMutex();                                                      // 0x3DC8B0
    virtual ~EMutex();                                             // 0x3DC908
    virtual bool Acquire(u32 timeout);                             // 0x3DC988
    virtual bool Release();                                        // 0x3DC9A8
    // Wii: the debug forms; both drop the file and line and call the plain ones.
    virtual bool Acquire(const char *file, int line, u32 timeout); // 0x3DC958
    virtual bool Release(const char *file, int line);              // 0x3DC9C8
};

// Wii: EThreadMutex, a recursive lock: mSem guards the owner and count, mLock is held while
// a thread owns it. Called on a member object, its functions are direct calls; through a
// pointer, virtual ones. PS2 vtable 0x4FE4C0, stored by its destructor (0x3DC4C0) and
// inlined in EResourceManager's. 0x38 bytes: EResourceManager stores its name at +0x38.
class EThreadMutex : public EMutex {
public:
    EMutex mLock; // 0x18
    int mOwner;   // 0x30  the owning thread's id (EThread::GetCurrentThreadId)
    int mCount;   // 0x34  how many times the owner has acquired it

    EThreadMutex();                    // 0x3DC9F0
    virtual ~EThreadMutex();           // 0x3DC4C0
    virtual bool Acquire(u32 timeout); // 0x3DCA98, waits forever whatever it is given
    virtual bool Release();            // 0x3DCB78
};

// Holds a lock for a scope. The PS2 code keeps the mutex pointer on the stack and releases it
// on each return (EResourceManager::GetRef); Wii inlines the same. The name is ours.
class EMutexLock {
public:
    EMutex *mMutex;

    EMutexLock(EMutex *mutex) : mMutex(mutex) { mutex->Acquire(0xFFFFFFFF); }
    ~EMutexLock() { mMutex->Release(); }
};

#endif
