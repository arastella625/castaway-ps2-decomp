#ifndef ENGINE_CORE_EENGINE_H
#define ENGINE_CORE_EENGINE_H

#include "common/types.h"

// Wii: HeapUseInfo, what the memory display shows for one heap. Fields from the EEngine
// getters, which fill every word but 0x1C.
struct HeapUseInfo {
    const char *mName; // 0x00
    // EEngine gives 1 for the system heap and 0 for the rings; the PS2 engine's ring
    // getters give the ring's size in KB. Meaning not proven.
    int mUsed;         // 0x04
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
    u32 mStart;        // 0x04  the PS2 engine's ring getters: the ring's base
    u32 mEnd;          // 0x08  and the base plus the size in KB, as the game computes it
    u8 pad_0xc[0x18];
    u8 field_0x24;     // 0x24  1 from the PS2 engine's getters, 0 from EEngine's
    u8 mHeapId;        // 0x25  as HeapUseInfo's
};

// Wii: EEngine. Only the heap getters are placed; the layout is not.
class EEngine {
public:
    u8 pad_0x0[0x20];
    class ERLevel *mCurrentLevel; // 0x20  GetCurrentLevel, inlined (SequenceManager)

    class ERLevel *GetCurrentLevel() { return mCurrentLevel; }
    void GetDMARingMemoryUseInfo(HeapUseInfo *info);     // 0x3E4518
    void GetDMARingHeapInfo(HeapInfo *info);             // 0x3E4548
    void GetTextureRingMemoryUseInfo(HeapUseInfo *info); // 0x3E4568
    void GetTextureRingHeapInfo(HeapInfo *info);         // 0x3E4598
    void GetMemoryUseSystemInfo(HeapUseInfo *info);      // 0x3E45B8
    void GetSystemHeapInfo(HeapInfo *info);              // 0x3E45F0
};

extern EEngine *_pEngine; // 0x4A0708

// Three counters for each ring, read only by the PS2 engine's getters, which address each
// with its own lui (so three globals, not one struct). What each counts is open: the first
// is subtracted from the size, the second shown in KB rounded up, the third as it is.
extern u32 gDMARingStat0;     // 0x4A1B4C
extern u32 gDMARingStat1;     // 0x4A1B50
extern u32 gDMARingStat2;     // 0x4A1B54
extern u32 gTextureRingStat0; // 0x4A3F68
extern u32 gTextureRingStat1; // 0x4A3F6C
extern u32 gTextureRingStat2; // 0x4A3F70
extern u32 gDMARingSize;     // 0x502AF8
extern u32 gTextureRingSize; // 0x502C60

// The PS2 build's engine, an EEngine subclass with no Wii counterpart (the name is ours).
// Its vtable (0x504578) has the four ring getters in the slots where EEngine's vtable
// (0x4FF584 on) has its own, so these override them; its destructor (0x432E40) ends in
// EEngine's. The DMA ring's base is at +0x44, the texture ring's at +0x48. Declared without
// its base until EEngine's layout is known.
class EPS2Engine {
public:
    u8 pad_0x0[0x44];
    u32 mDMARingBase;     // 0x44
    u32 mTextureRingBase; // 0x48

    void GetDMARingMemoryUseInfo(HeapUseInfo *info);     // 0x4332F8
    void GetDMARingHeapInfo(HeapInfo *info);             // 0x433368
    void GetTextureRingMemoryUseInfo(HeapUseInfo *info); // 0x4333A8
    void GetTextureRingHeapInfo(HeapInfo *info);         // 0x433418
};

#endif
