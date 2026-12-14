#ifndef GAME_CAS_CASSCENEINGAME_H
#define GAME_CAS_CASSCENEINGAME_H

#include "common/types.h"

// Wii: CasSceneInGame, the create-a-sim scene opened from a running game (the changing hut).
// Like CasSceneDefault, its base CasScene is not laid out, so only the getters at the end of
// the vtable are declared. The PS2 vtable holds 0x149EE0, 0x149EE8, 0x149F88, 0x149EC0,
// 0x149ED0 and 0x149F40 in the slots the Wii fills with GetRoomID, GetAmbientScoreName,
// GetMirrorCorners, GetSceneName, GetRoomModelId and DoFirstUpdate. The slot before them is
// DrawRoom, and 0x4AB320 holds the zero word that ends the table.
class CasSceneInGame {
public:
    // 0x4AB210. Wii: CAS_INGAME_ROOM_ID.
    static u32 CAS_INGAME_ROOM_ID;

    virtual int GetRoomID() const;                   // 0x149EE0  1
    virtual const char *GetAmbientScoreName() const; // 0x149EE8  "scoreCAS"
    virtual const char *GetSceneName() const;        // 0x149EC0  "ingame"
    virtual u32 GetRoomModelId() const;              // 0x149ED0
};

#endif
