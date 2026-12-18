#ifndef BASE_CORE_ESINGLELOCK_H
#define BASE_CORE_ESINGLELOCK_H

#include "base/core/ESyncObject.h"

// Holds a lock and remembers whether it was taken, like MFC's CSingleLock, whose two members
// have the same bodies. Our name: the Wii has no copy. EORDbgTrace (0x3D7090) makes one on its
// stack and sets the last field to 1.
class ESingleLock {
public:
    ESyncObject *mObject; // 0x0
    bool mLocked;         // 0x4
    int field_0x8;        // 0x8

    bool Lock(u32 timeout); // 0x3DDF68
    bool Unlock();          // 0x3DDFA8
};

#endif
