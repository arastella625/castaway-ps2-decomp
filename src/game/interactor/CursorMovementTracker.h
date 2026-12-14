#ifndef GAME_INTERACTOR_CURSORMOVEMENTTRACKER_H
#define GAME_INTERACTOR_CURSORMOVEMENTTRACKER_H

#include "common/types.h"

namespace InteractorModule {

// Wii: InteractorModule::CursorMovementTracker, which moves a screen cursor from the stick
// and slows it near the edges. Only what LSMTarget::SetCursor calls is declared. The size is
// not proven: 0x34 is the span LSMTarget gives it, up to its cursor at 0x19C.
class CursorMovementTracker {
public:
    void SetCursor(int x, int y); // 0x176F50
    void Reset();                 // 0x176F98

    u32 pad_0x0[0xd];
};

} // namespace InteractorModule

#endif
