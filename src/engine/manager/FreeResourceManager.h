#ifndef ENGINE_MANAGER_FREERESOURCEMANAGER_H
#define ENGINE_MANAGER_FREERESOURCEMANAGER_H

#include "common/types.h"

class EAHeap;

// Wii: FreeResourceManager, the list of unreferenced resources a manager frees to make room.
// Wii's constructor sets a mutex pointer at 0x1C and two words at 0xCA0 and 0xCA4; PS2 reads
// the count 4 bytes earlier. Only the count is placed here.
class FreeResourceManager {
public:
    u8 pad_0x0[0xc9c];
    u32 mUnreferencedCount; // 0xC9C

    u32 GetUnreferencedResourceCount();
    // Wii: frees unreferenced resources until `size` bytes are free, skipping those in `heap`.
    int MakeSpaceExceptInThisHeap(EAHeap *heap, int size); // 0x40E418
    int MakeSpace(int size);
};

#endif
