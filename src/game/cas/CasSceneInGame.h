#ifndef GAME_CAS_CASSCENEINGAME_H
#define GAME_CAS_CASSCENEINGAME_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasScene.h"

// Wii: CasSceneInGame, the create-a-sim scene opened from a running game (the changing hut).
// PS2 vtables 0x4AB250 and 0x4AB328 (CasListener's).
class CasSceneInGame : public CasScene {
public:
    class EResource *field_0xb0;  // 0xb0
    class EMirrorPortal *mMirror; // 0xb4  Wii +0xB0

    static const EVec3 kMirrorClothingCorners[4]; // 0x50AB10  Wii's name

    CasSceneInGame();                                     // 0x149EF8
    virtual void Reload();                                // 0x140B70
    virtual void DrawRoom(ERC *erc, const EMat4 &orient); // 0x141038
    virtual int GetMirrorCorners(EVec3 *corners) const;   // 0x149F88
    virtual void DoFirstUpdate();                         // 0x149F40
    void SetMirrorProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane); // 0x149FC0
    virtual ~CasSceneInGame();                          // 0x140A30

    // 0x4AB210. Wii: CAS_INGAME_ROOM_ID.
    static u32 CAS_INGAME_ROOM_ID;

    virtual int GetRoomID() const;                   // 0x149EE0  1
    virtual const char *GetAmbientScoreName() const; // 0x149EE8  "scoreCAS"
    virtual const char *GetSceneName() const;        // 0x149EC0  "ingame"
    virtual u32 GetRoomModelId() const;              // 0x149ED0
};

#endif
