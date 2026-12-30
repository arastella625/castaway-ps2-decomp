#ifndef ENGINE_MANAGER_FREERESOURCEMANAGER_H
#define ENGINE_MANAGER_FREERESOURCEMANAGER_H

#include "common/types.h"
#include "base/core/EThreadMutex.h"

class EAHeap;
class EResource;

// Wii: FreeResourceManager, the list of unreferenced resources a manager frees to make room.
// Wii's constructor sets a mutex pointer at 0x1C and two words at 0xCA0 and 0xCA4; PS2 reads
// the count 4 bytes earlier. EResourceManager's destructor runs ~EMutex on the first 0x18
// bytes, so the class starts with a mutex; the destructor is implicit.
class FreeResourceManager {
public:
    EMutex mMutex; // 0x00
    EThreadMutex *mManagerMutex; // 0x18  Wii 0x1C
    EResource *mUnreferenced[800]; // 0x1C
    u32 mUnreferencedCount; // 0xC9C
    u32 mMaxUnreferenced;   // 0xCA0  800

    FreeResourceManager(EThreadMutex *mutex); // 0x413A88

    u32 GetUnreferencedResourceCount();
    // Wii: adds a resource with no references to the list, or takes one off (true if it was
    // there).
    void AddItem(EResource *resource);    // 0x413AD0
    bool RemoveItem(EResource *resource); // 0x413BA0
    // Wii: frees unreferenced resources until `size` bytes are free, skipping those in `heap`.
    int MakeSpaceExceptInThisHeap(EAHeap *heap, int size); // 0x40E418
    int MakeSpace(int size);
};

#endif
