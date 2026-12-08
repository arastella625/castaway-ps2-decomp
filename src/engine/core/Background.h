#ifndef ENGINE_CORE_BACKGROUND_H
#define ENGINE_CORE_BACKGROUND_H

#pragma interface

#include "common/types.h"
#include "base/ngc/EThread.h"
#include "base/core/EMsgQueue.h"

// Wii: Background, the interface of the engine's background worker thread. No fields, so its
// vptr is at 0.
class Background {
public:
    virtual ~Background();
};

// Wii: BackgroundImpl, a Background that is also an EThread (at +4: the PS2 vtable at
// 0x4FF6E8 has EThread's slots with a -4 adjustment) and runs the commands sent to its
// message queue. Laid out from Init, which the Wii build shows with the same steps.
class BackgroundImpl : public Background, public EThread {
public:
    bool mInitialized;    // 0x28  Wii 0x344: set once the thread is started
    u8 pad_0x2c[0x18];
    EMsgQueue mCommands;  // 0x44  Wii 0x364

    void Init(); // 0x3E3C60, the name list's "EEngine::InitResourceManagers"
};

#endif
