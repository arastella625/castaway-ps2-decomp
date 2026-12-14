#ifndef GAME_CAS_CASSCENEDEFAULT_H
#define GAME_CAS_CASSCENEDEFAULT_H

#include "common/types.h"

// Wii: CasSceneDefault, the create-a-sim scene of a new game. It derives from CasScene, which
// has CasListener as a second base at +4; neither is laid out yet, so only the getters at the
// end of the vtable are declared.
//
// The names come from the slot order. The Wii vtable ends DrawRoom, GetRoomID,
// GetAmbientScoreName, GetMirrorCorners, GetSceneName, GetRoomModelId, DoFirstUpdate. The PS2
// table whose zero word is at 0x4AB530 has 0x143720, 0x143728, 0x149B98, 0x143700, 0x143710
// and 0x149B48 in the last six of those slots. CasSceneInGame's has the same shape, with
// "ingame" where this one has "default".
class CasSceneDefault {
public:
    // 0x4AAF78. Wii: CAS_DEFAULT_ROOM_ID, the room model this scene loads.
    static u32 CAS_DEFAULT_ROOM_ID;

    virtual int GetRoomID() const;                   // 0x143720  0
    virtual const char *GetAmbientScoreName() const; // 0x143728  "scoreCAS"
    virtual const char *GetSceneName() const;        // 0x143700  "default"
    virtual u32 GetRoomModelId() const;              // 0x143710
};

#endif
