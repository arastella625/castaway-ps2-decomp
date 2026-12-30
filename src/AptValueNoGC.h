#ifndef APTVALUENOGC_H
#define APTVALUENOGC_H

#pragma interface

#include "AptValue.h"
#include "AptValueGCAllocator.h"

// Wii: AptValueNoGC, a value the collector never sees, allocated from the non-GC pool.
class AptValueNoGC : public AptValue {
public:
    AptValueNoGC(AptVirtualFunctionTable_Indices type) : AptValue(type) {}
    virtual bool IsGarbageCollected() const;  // 0x37B1F0
    virtual void RegisterReferences() const;  // 0x37B1F8

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
};

// Wii: AptNone, the undefined value. Its count is pinned at 0xFFF, so AddRef and Release do
// nothing. PS2 vtable 0x4F1230, stored by the destructor (0x3AC988); 12 bytes.
class AptNone : public AptValueNoGC {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptNone() : AptValueNoGC((AptVirtualFunctionTable_Indices)3)
    {
        setIsDefined(false);
        setRefCount(0xFFF);
    }
    virtual void AddRef(const char *function, const char *file, int line);
    virtual void Release(const char *function, const char *file, int line);
    virtual ~AptNone();
};

// Wii: AptExtern, the script's extern object: its members are the game's own values, so setting
// one calls the game. Counted no more than AptNone.
class AptExtern : public AptValueNoGC {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptExtern() : AptValueNoGC((AptVirtualFunctionTable_Indices)0xb)
    {
        setGCRoot(1);
        setRefCount(0xFFF);
    }
    virtual void AddRef(const char *function, const char *file, int line);
    virtual void Release(const char *function, const char *file, int line);
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
    virtual ~AptExtern(); // 0x3ACA78
};

#endif
