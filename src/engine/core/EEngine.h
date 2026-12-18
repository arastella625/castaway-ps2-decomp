#ifndef ENGINE_CORE_EENGINE_H
#define ENGINE_CORE_EENGINE_H

#pragma interface

#include "common/types.h"
#include "base/core/EGlobalManager.h"
#include "base/ngc/ESemaphore.h"
#include "engine/core/EClockMan.h"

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

// Wii: EEngine, which starts the subsystems and frames every update. PS2 vtable 0x4FF508, slots
// in the Wii's order. The Wii's two clocks and level pointer sit 8 bytes later.
class EEngine : public EGlobalManagerClient {
public:
    bool mInitialized;      // 0x04  set at the end of Init
    bool mVariableRate;     // 0x08  GetMinRetraces: 1 when clear, else the last frame's retraces
    bool field_0xc;         // 0x0C  1 from the constructor
    EClock mFrameClock;     // 0x10  restarted by every PreFrameUpdate
    EClock mCpuClock;       // 0x18  from PreFrameUpdate to PostFrameUpdate: _cputime
    class ERLevel *mCurrentLevel; // 0x20  GetCurrentLevel, inlined (SequenceManager)
    ESemaphore mFrameReady; // 0x24  PreFrameUpdate waits on it, FrameComplete queues it

    EEngine(); // 0x3E2B28

    virtual ~EEngine();                                          // 0x3E41F8
    virtual bool ManagedStartup();                               // 0x3E3EF8
    virtual void ManagedShutdown();                              // 0x3E4290
    virtual bool Init();                                         // 0x3E2C50
    virtual void EnterMovieMode();                               // 0x3E4368
    virtual void ExitMovieMode();                                // 0x3E4398
    virtual void PreFrameUpdate();                               // 0x3E2D98
    virtual void PostFrameUpdate();                              // 0x3E43C8
    virtual void Idle();                                         // 0x3E4500
    virtual void ShutdownThreads(bool shutdownResources);        // 0x3E42A0
    virtual void Reboot();                                       // 0x3E3ED8
    virtual int GetClockCycles();                                // 0x3E3EE0
    virtual void GetMemoryUseSystemInfo(HeapUseInfo *info);      // 0x3E45B8
    virtual void GetSystemHeapInfo(HeapInfo *info);              // 0x3E45F0
    virtual void GetDMARingMemoryUseInfo(HeapUseInfo *info);     // 0x3E4518
    virtual void GetDMARingHeapInfo(HeapInfo *info);             // 0x3E4548
    virtual void GetTextureRingMemoryUseInfo(HeapUseInfo *info); // 0x3E4568
    virtual void GetTextureRingHeapInfo(HeapInfo *info);         // 0x3E4598
    virtual void ResetRingPeakUsage();                           // 0x3E3EE8
    virtual bool InitSubsystems();                               // 0x3E31B8
    virtual bool InitFileSystem();                               // 0x3E44C0
    virtual bool InitResourceManagers();                         // 0x3E32D8
    virtual void ShutdownResourceManagers();                     // 0x3E34F0
    virtual void SignalShutdown();                               // 0x3E3EF0

    class ERLevel *GetCurrentLevel() { return mCurrentLevel; }
    int GetMinRetraces();                // 0x3E4348
    void FrameComplete();                // 0x3E4460
    void ClearCurrentLevel(void *level); // 0x3E44E8
    // Empty in this build, as on the Wii.
    void PrintBanner();        // 0x3E4498
    void PrintConfiguration(); // 0x3E44A0
    void PrintHeapInfo();      // 0x3E44A8
    void PrintPoolInfo();      // 0x3E44B0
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
// Its vtable (0x504578) has the four ring getters in EEngine's slots, and its destructor
// (0x432E40) ends in EEngine's. The DMA ring's base is at +0x44, the texture ring's at +0x48.
// Declared without its base until the rest of its slots are.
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
