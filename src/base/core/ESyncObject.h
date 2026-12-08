#ifndef BASE_CORE_ESYNCOBJECT_H
#define BASE_CORE_ESYNCOBJECT_H

#pragma interface

#include "common/types.h"

// Wii: ESyncObject, the base of the engine's locks. It has no fields, so its vptr is at 0,
// where EResourceManager::GetRef reads it through a lock's pointer. Slots in Wii's order;
// PS2 vtable 0x4FE540 has the two pure ones too. The functions return a value: declared
// void, the callers' register choice moves (EResourceManager::CloseArchiveFile).
class ESyncObject {
public:
    ESyncObject();          // 0x3DF198, out of line on PS2 (ESemaphore's constructor calls it)
    virtual ~ESyncObject(); // 0x3DF1B0
    virtual bool Acquire(u32 timeout);
    virtual bool Release();
    virtual bool Release(u32 count, u32 *previous); // 0x3DF1E0
};

#endif
