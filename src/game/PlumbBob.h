#ifndef GAME_PLUMBBOB_H
#define GAME_PLUMBBOB_H

#include "common/EVec3.h"

// Wii: PlumbBob, the marker over the selected Sim (game/unity on Wii). Only what decompiled
// code calls is declared.
class PlumbBob {
public:
    // Wii: PlumbBob starts with its Physics base; PhysicsGetPos returns this position
    // (DirectInteractor::GetInteractorInfo reads x and y).
    EVec3 mPos;  // 0x00

    // 0x34E330: tests the instance, calls Shutdown, destroys it and clears the pointer, as the
    // Wii's does; ChangeHouseDemolishHouse::Update calls it where the Wii calls ShutdownAll.
    static void ShutdownAll();

    // Wii: GetPlumbob, inlined on PS2 (SimInteractor::OnStop).
    static PlumbBob *GetPlumbob() { return s_pPlumbBob; }
    // Wii: SetState(PlumbBob_MotionState); SimInteractor::OnStop passes 3.
    void SetState(int state); // 0x34E4E0

    static PlumbBob *s_pPlumbBob; // 0x50A6B0
};

// Wii: PlumbBobOwner, the part of an ESimPerson (PS2 +0x4F0) that can hold the marker.
class PlumbBobOwner {
public:
    void GrabPlumbBob(PlumbBobOwner *owner) const; // 0x34EB28
};

#endif
