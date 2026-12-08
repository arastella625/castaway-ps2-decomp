#ifndef APTVALUEGC_H
#define APTVALUEGC_H

#pragma interface

#include "AptValue.h"
#include "AptValueGCAllocator.h"

// Wii: AptValueGC, a value the garbage collector tracks, allocated from the GC pool. Its
// destructor is implicit: the game's destructors of its subclasses call ~AptValue directly
// and store no AptValueGC vtable.
class AptValueGC : public AptValue {
public:
    virtual bool IsGarbageCollected() const;

    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    static void operator delete(void *block, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)block, size);
    }
};

#endif
