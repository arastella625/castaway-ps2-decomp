#ifndef GAME_INTERACTOR_CURSORMOVEMENTTRACKER_H
#define GAME_INTERACTOR_CURSORMOVEMENTTRACKER_H

#include "common/types.h"

namespace InteractorModule {

// Wii: InteractorModule::CursorMovementTracker, which moves a screen cursor from the stick
// and slows it near the edges. The size is not proven: 0x34 is the span LSMTarget gives it, up
// to its cursor at 0x19C.
class CursorMovementTracker {
public:
    CursorMovementTracker(int a, int b, int c, int d); // 0x176ED8
    void SetEdgeFuzziness(int size); // 0x176F48
    void SetCursor(int x, int y); // 0x176F50
    void Reset();                 // 0x176F98

    f32 field_0x0;    // 0x00  400 after the constructor
    u32 pad_0x4;
    int field_0x8;    // 0x08
    int mEdgeFuzziness; // 0x0c  Wii SetEdgeFuzziness; 20 after the constructor
    int field_0x10;   // 0x10  the constructor's four: the box's left, right, top and bottom,
    int field_0x14;   // 0x14  by the Wii, which widens the second for wide screens
    int field_0x18;   // 0x18
    int field_0x1c;   // 0x1c
    int mX;           // 0x20  the cursor
    int mY;           // 0x24
    int field_0x28;   // 0x28
    u32 pad_0x2c[2];
};

} // namespace InteractorModule

#endif
