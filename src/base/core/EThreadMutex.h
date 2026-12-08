#ifndef BASE_CORE_ETHREADMUTEX_H
#define BASE_CORE_ETHREADMUTEX_H

#pragma interface

#include "common/types.h"

// Wii: ESyncObject, the base of the engine's locks. It has no fields, so its vptr is at 0,
// where EResourceManager::GetRef reads it through a lock's pointer. Slots in Wii's order.
// The functions return a value: declared void, the callers' register choice moves
// (EResourceManager::CloseArchiveFile).
class ESyncObject {
public:
    ESyncObject();          // 0x3DF198, out of line on PS2 (ESemaphore's constructor calls it)
    virtual ~ESyncObject(); // 0x3DF1B0
    virtual bool Acquire(u32 timeout);
    virtual bool Release();
    virtual bool Release(u32 count, u32 *previous);
    virtual bool Acquire(const char *file, int line, u32 timeout);
};

// Wii: EThreadMutex (through EMutex), a recursive lock. Called on a member object, its
// functions are direct calls; through a pointer, virtual ones. The size is EResourceManager's
// gap before its name, which EResourceManager::Init stores at +0x38 (Wii's mutex is 0x40).
class EThreadMutex : public ESyncObject {
public:
    u8 pad_0x4[0x34];

    virtual bool Acquire(u32 timeout); // 0x3DCA98, ~0 to wait forever
    virtual bool Release();            // 0x3DCB78
};

// Holds a lock for a scope. The PS2 code keeps the mutex pointer on the stack and releases it
// on each return (EResourceManager::GetRef); Wii inlines the same. The name is ours.
class EMutexLock {
public:
    EThreadMutex *mMutex;

    EMutexLock(EThreadMutex *mutex) : mMutex(mutex) { mutex->Acquire(0xFFFFFFFF); }
    ~EMutexLock() { mMutex->Release(); }
};

#endif
