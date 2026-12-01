#ifndef BASE_CORE_ETHREADMUTEX_H
#define BASE_CORE_ETHREADMUTEX_H

#include "common/types.h"

// Wii: EThreadMutex, a recursive lock. Its Acquire and Release are virtual on Wii; the PS2
// code calls them on member objects, where the call is direct either way, so only their
// names and addresses are declared. The size is EResourceManager's gap before its name.
// Both return a value: declared void, the caller's register choice moves
// (EResourceManager::CloseArchiveFile's v1).
class EThreadMutex {
public:
    u8 pad_0x0[0x40];

    bool Acquire(u32 timeout); // 0x3DCA98, ~0 to wait forever
    bool Release();            // 0x3DCB78
};

#endif
