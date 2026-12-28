#ifndef GAME_SCROLLINGTEXTBOX_H
#define GAME_SCROLLINGTEXTBOX_H

#pragma interface

#include "common/types.h"

struct EVec4;

// Wii: ScrollingTextBox (game/unity), the credits' text. Only its destructor is left on both
// builds. PS2 vtable 0x4DB160. Names ours.
class ScrollingTextBox {
public:
    u16 *mText;         // 0x00
    u32 pad_0x4[8];     // 0x04
    EVec4 *mLines;      // 0x24  Wii frees it as an EVec4
    u32 pad_0x28[5];    // 0x28
    int mShader;        // 0x3c  the reference to shader 0x849F54BD
    // vptr                0x40

    virtual ~ScrollingTextBox(); // 0x34EBE0
};

#endif
