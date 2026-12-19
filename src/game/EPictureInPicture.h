#ifndef GAME_EPICTUREINPICTURE_H
#define GAME_EPICTUREINPICTURE_H

#include "common/types.h"

// Wii: EPictureInPicture (game/unity), the inset view the game shows of a Sim or object for a
// while. Its fields are the Wii's less 4: the Wii keeps its vptr at 0, PS2 after the fields
// (not declared yet). Names are ours unless said.
class EPictureInPicture {
public:
    int mActive;        // 0x000  Wii +0x04, a byte; Update does nothing without it
    int field_0x4;      // 0x004  Wii +0x08; cleared, the view resets
    int field_0x8;      // 0x008  Wii +0x0C; 1 after resetPiP
    int field_0xc;      // 0x00c
    s16 field_0x10;     // 0x010
    u8 pad_0x12[0xfe];
    int field_0x110;    // 0x110  Wii +0x114, a byte
    f32 mTime;          // 0x114  Wii +0x118: seconds shown so far
    f32 mDuration;      // 0x118  Wii +0x11C: how long to show it; 0 is until reset
    u32 pad_0x11c;
    int field_0x120;    // 0x120  Wii +0x121, a byte

    // Wii's names.
    void Update();                 // 0x34DCF8
    f32 ClampToPixelX(f32 x);      // 0x34DE68
    f32 ClampToPixelY(f32 y);      // 0x34DEB8
    void resetPiP();               // 0x34DF10
};

#endif
