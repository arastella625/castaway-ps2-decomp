#ifndef GAME_STATEMACHINE_INLEVELBASESTATE_H
#define GAME_STATEMACHINE_INLEVELBASESTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

#include "game/simulator/core/UIDialog.h"

class EResource;
class UIObjectBase;

// Wii: InLevelBaseState, the flow state that runs a lot. PS2 vtable 0x4BF138: its destructor
// (0x266A08, 436 bytes against the Wii's 512) stores it, and its slots hold this class's
// Shutdown, Reset, Update (0x265150) and Draw. The name list had the two swapped:
// 0x4BF0F0 is InLevelStoryState's, whose implicit destructor (0x26F980) only calls 0x266A08.
//
// The Wii constructor builds a UIDialog at +0x7C and zeroes words from +0x11C to +0x154 and
// bytes at +0x158 and +0x159. The last four are at PS2 +0x144 to +0x150, the bytes as words:
// Reset clears the same four in the same order. The rest is not laid out yet.
class InLevelBaseState : public StateMachineFlow {
public:
    u32 mInteractorType;    // 0x78  player 0's, to give back after the pause menu. Name ours
    UIDialog mDialog;       // 0x7c  ends at 0x110
    UIObjectBase *mUI[8];   // 0x110  the destructor deletes these eight and the next, one by one
    UIObjectBase *field_0x130;
    UIObjectBase *field_0x134; // the plan screen
    UIObjectBase *field_0x138; // the crafting screen
    UIObjectBase *field_0x13c; // the collections
    UIObjectBase *field_0x140; // the goals
    int field_0x144;        // 0x144  Wii +0x150; Reset and Shutdown clear it
    EResource *mResource;   // 0x148  Wii +0x154; Reset and Shutdown drop the reference
    int field_0x14c;        // 0x14c  Wii +0x158, a byte; Reset clears it
    int field_0x150;        // 0x150  Wii +0x159, a byte; Reset clears it

    InLevelBaseState(int id); // 0x266868, not written yet

    virtual ~InLevelBaseState();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds); // 0x265150
    virtual void Draw(ERC *erc);        // 0x26FAE8, not written yet

    // Wii's name: remembers in _globals whether player 0 has an interactor of type 1.
    void SavePlayerInteractorState() const; // 0x26FB30
    void HandleFlowToIngameDialog();        // 0x26FA70  Wii's name
    void HandleExitToMainMenu();            // 0x266778  Wii's name
};

#endif
