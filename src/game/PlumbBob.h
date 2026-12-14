#ifndef GAME_PLUMBBOB_H
#define GAME_PLUMBBOB_H

// Wii: PlumbBob, the marker over the selected Sim (game/unity on Wii). Only what decompiled
// code calls is declared.
class PlumbBob {
public:
    // 0x34E330: tests the instance, calls Shutdown, destroys it and clears the pointer, as the
    // Wii's does; ChangeHouseDemolishHouse::Update calls it where the Wii calls ShutdownAll.
    static void ShutdownAll();
};

#endif
