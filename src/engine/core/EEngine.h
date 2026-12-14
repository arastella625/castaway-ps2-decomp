#ifndef ENGINE_CORE_EENGINE_H
#define ENGINE_CORE_EENGINE_H

#include "common/types.h"

// Wii: HeapUseInfo, what the memory display shows for one heap. Fields from the EEngine
// getters, which fill every word but 0x1C.
struct HeapUseInfo {
    const char *mName; // 0x00
    int mUsed;         // 0x04  1 for the system heap, 0 for the rings (meaning not proven)
    int field_0x8;     // 0x08
    int field_0xc;     // 0x0C
    int field_0x10;    // 0x10
    int field_0x14;    // 0x14
    int field_0x18;    // 0x18
    int field_0x1c;    // 0x1C
    u8 mHeapId;        // 0x20  0x14 DMA ring, 0x15 texture ring, 0x17 system heap
};

// Wii: HeapInfo, a heap's name and id for the same display.
struct HeapInfo {
    const char *mName; // 0x00
    u8 pad_0x4[0x20];
    u8 field_0x24;     // 0x24
    u8 mHeapId;        // 0x25  as HeapUseInfo's
};

// Wii: EEngine. Only the heap getters are placed; the layout is not.
class EEngine {
public:
    void GetDMARingMemoryUseInfo(HeapUseInfo *info);     // 0x3E4518
    void GetDMARingHeapInfo(HeapInfo *info);             // 0x3E4548
    void GetTextureRingMemoryUseInfo(HeapUseInfo *info); // 0x3E4568
    void GetTextureRingHeapInfo(HeapInfo *info);         // 0x3E4598
    void GetMemoryUseSystemInfo(HeapUseInfo *info);      // 0x3E45B8
    void GetSystemHeapInfo(HeapInfo *info);              // 0x3E45F0
};

#endif
