#ifndef ENGINE_CORE_BACKGROUND_H
#define ENGINE_CORE_BACKGROUND_H

#pragma interface

#include "common/types.h"
#include "base/ngc/EThread.h"
#include "base/core/EMsgQueue.h"
#include "base/core/EThreadMutex.h"

// Wii: BackgroundCmd, one request for the background thread: 2 stop, 3 run a routine, 4 run
// a routine with an argument; Flush sends type 1 with a semaphore to wait on.
struct BackgroundCmd {
    int mType;      // 0x00
    void *mRoutine; // 0x04  the routine, or Flush's semaphore
    int field_0x8;  // 0x08
    void *mArg;     // 0x0C
    // Wii: the inline constructor clears only the argument.
    BackgroundCmd() : mArg(0) {}
};

// Wii: Background, the interface of the engine's background worker thread. No fields, so its
// vptr is at 0. Slots in Wii's order, which the PS2 vtable (0x4FF710) and Shutdown's two
// virtual calls follow; each PS2 slot holds the function matched under that name.
class Background {
public:
    virtual ~Background() {} // inlined into ~BackgroundImpl
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void TerminateThread() = 0;
    virtual bool IsCallingThread() = 0;
    virtual void Update() = 0;
    virtual void Flush() = 0;
    virtual void ExecuteRoutine(void (*routine)()) = 0;
    virtual void ExecuteArgRoutine(void (*routine)(void *), void *arg) = 0;
};

// Wii: BackgroundImpl, a Background that is also an EThread (at +4: the PS2 vtable at
// 0x4FF6E8 has EThread's slots with a -4 adjustment) and runs the commands sent to its
// message queue. Laid out from Init, which the Wii build shows with the same steps.
// vtables.txt checks the primary table (0x4FF710); verify_vtables.py picks the probe's
// primary table when there are two, so the EThread one is not checked.
class BackgroundImpl : public Background, public EThread {
public:
    bool mInitialized;    // 0x28  Wii 0x344: set once the thread is started
    EMutex mMutex;        // 0x2c
    EMsgQueue mCommands;  // 0x44  Wii 0x364

    virtual ~BackgroundImpl();                                         // 0x3E3B30
    virtual void Init();            // 0x3E3C60, the name list's "EEngine::InitResourceManagers"
    virtual void Shutdown();                                           // 0x3E3BB8
    virtual void TerminateThread();                                    // 0x3E3C20
    virtual bool IsCallingThread();                                    // 0x3E3B08
    virtual void Update();                                             // 0x3E3CC8
    virtual void Flush();                                              // 0x3E3DA0
    virtual void ExecuteRoutine(void (*routine)());                    // 0x3E3CD0
    virtual void ExecuteArgRoutine(void (*routine)(void *), void *arg); // 0x3E3D20
    void SendCommand(BackgroundCmd *command);                          // 0x3E3D80
    // EThread's slot: the thread's body, in the secondary table with a -4 adjustment.
    virtual void Main();                                               // 0x3E26B0
};

// Wii: _pBackground, the engine's background thread; Shutdown clears it.
extern BackgroundImpl *_pBackground; // 0x57B2D0

#endif
