#ifndef GAME_CAS_CASSCENEDEFAULT_H
#define GAME_CAS_CASSCENEDEFAULT_H

#include "common/types.h"
#include "game/cas/Fader.h"

class CasMediator;
class CELTarget;
class EMidLotInstance;

// Wii: CasSceneDefault, the create-a-sim scene of a new game. It derives from CasScene, which
// has CasListener as a second base at +4; neither is laid out yet, so only the getters at the
// end of the vtable are declared.
//
// The names come from the slot order. The Wii vtable ends DrawRoom, GetRoomID,
// GetAmbientScoreName, GetMirrorCorners, GetSceneName, GetRoomModelId, DoFirstUpdate. The PS2
// table whose zero word is at 0x4AB530 has 0x143720, 0x143728, 0x149B98, 0x143700, 0x143710
// and 0x149B48 in the last six of those slots. CasSceneInGame's has the same shape, with
// "ingame" where this one has "default".
// Field offsets are PS2's (Wii + 4, its bytes words here), from PlayClosingSequence. The
// CasListener base sits at +4: its mediator, then its vptr.
class CasSceneDefault {
public:
    u32 field_0x0;              // 0x00
    CasMediator *mMediator;     // 0x04  CasListener base
    u32 pad_0x8[0x2c];
    EMidLotInstance *mMidLot;   // 0xb8  Wii +0xB4
    u32 pad_0xbc[0xc];
    int mClosing;               // 0xec  Wii byte +0xE8; PlayClosingSequence runs once
    u32 pad_0xf0;
    f32 field_0xf4;             // 0xf4  Wii +0xF0
    Fader mFader;               // 0xf8  Wii +0xF4
    CELTarget *mCELTarget;      // 0x108 Wii +0x104
    int mOwnsCELTarget;         // 0x10c Wii byte +0x108

    // 0x4AB068. Wii: kSnapShotSamples, the camera-shutter sound.
    static u32 kSnapShotSamples;

    void PlayClosingSequence();

    // 0x4AAF78. Wii: CAS_DEFAULT_ROOM_ID, the room model this scene loads.
    static u32 CAS_DEFAULT_ROOM_ID;

    virtual int GetRoomID() const;                   // 0x143720  0
    virtual const char *GetAmbientScoreName() const; // 0x143728  "scoreCAS"
    virtual const char *GetSceneName() const;        // 0x143700  "default"
    virtual u32 GetRoomModelId() const;              // 0x143710
};

#endif
