#ifndef ENGINE_GRAPHICS_E3DWINDOW_H
#define ENGINE_GRAPHICS_E3DWINDOW_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/EWindow.h"

// Wii: E3DWindow, a window with a camera. Only what CasScene uses is declared; its vtable is
// 0x501008. The matrices make it need 16-byte alignment, so it has its own operator new.
class E3DWindow : public EWindow {
public:
    u8 pad_0xa0[0x2b0]; // CasScene's constructor allocates 0x350 bytes

    E3DWindow(); // 0x3EA0E0

    // Wii: EWindow's, __nw__7EWindow; inlined on PS2.
    void *operator new(unsigned int size)
    {
        return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
    }
};

#endif
