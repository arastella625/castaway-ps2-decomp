#ifndef GAME_BG_H
#define GAME_BG_H

#include "base/ngc/ESleep.h"

// Wii: BG and its one instance _bg, the background thread's job. No field is read.
class BG {
public:
    static bool s_bBGComplete; // 0x50A708

    // Inlined on PS2 (PreGameState::Update).
    static bool IsComplete()
    {
        ESleep sleep;
        sleep.Sleep(0x10);
        return s_bBGComplete;
    }
    // Wii: End, a const member of _bg; inlined on PS2 (BGExec_SetDefaults). Marks the
    // background call finished.
    static void End() { s_bBGComplete = true; }
};

// Wii: BGCall_IsComplete, inlined on PS2, and BGCall_LoadDefaultNeighborhood.
inline bool BGCall_IsComplete() { return BG::IsComplete(); }
void BGCall_LoadDefaultNeighborhood(); // 0x345090

// Wii: the background thread's side of each BGCall; it runs the work, then BG::End.
void BGExec_SetDefaults(); // 0x271DB0

#endif
