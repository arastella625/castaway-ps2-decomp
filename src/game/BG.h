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
    static void Start() { s_bBGComplete = false; } // Wii's name; before a job is handed over
};

// Wii: BGCall_IsComplete, inlined on PS2, and BGCall_LoadDefaultNeighborhood.
inline bool BGCall_IsComplete() { return BG::IsComplete(); }
void BGCall_LoadDefaultNeighborhood(); // 0x345090
void BGCall_LoadHouse();                  // 0x3450D0
void BGCall_CurHouseInit();               // 0x345110
void BGCall_SetCurHouse();                // 0x345190
void BGCall_FlushResQueue();              // 0x345150
void BGCall_SetGameModeAndResumeSounds(); // 0x3451D0
void BGCall_CASTargetInit(bool skipUI);   // 0x345208
void BGExec_CASTargetInit();              // 0x3513F0

extern bool s_casTargetSkipUI; // 0x49A78C  Wii's name: what the job passes to the target

// Wii: the background thread's side of each BGCall; it runs the work, then BG::End.
void BGExec_SetDefaults(); // 0x271DB0
void BGExec_LoadDefaultNeighborhood(); // 0x3512C0
void BGExec_LoadHouse();     // 0x3512F0
void BGExec_CurHouseInit();  // 0x351338
void BGExec_FlushResQueue(); // 0x351368
void BGExec_SetCurHouse();   // 0x3513A8

#endif
