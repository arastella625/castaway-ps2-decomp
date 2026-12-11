#ifndef GAME_SIMULATOR_CORE_CGZSNDSYS_H
#define GAME_SIMULATOR_CORE_CGZSNDSYS_H

// Wii: cGZSndSys, the sound system. Only what ChangeHouseUnloadHouse::Reset calls.
class cGZSndSys {
public:
    static void FreeUnusedSounds(); // 0x24B278
};

#endif
