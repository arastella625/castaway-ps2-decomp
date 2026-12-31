#ifndef GAME_CAS_CASSCENEDEFAULT_H
#define GAME_CAS_CASSCENEDEFAULT_H

#pragma interface

#include "common/types.h"
#include "common/EGlobal.h"
#include "game/cas/CasScene.h"
#include "game/cas/Fader.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/tsc6/CELTarget.h"

class CasMediator;
class EMidLotInstance;

// Wii: CasSceneDefault, the create-a-sim scene of a new game, on the boat. Its closing
// sequence is six snapshots of the crew. PS2 vtables 0x4AB460 and 0x4AB538 (CasListener's).
class CasSceneDefault : public CasScene {
public:
    class EResource *field_0xb0; // 0xb0
    class EMirrorPortal *mMirror; // 0xb4  Wii +0xB0
    EMidLotInstance *mMidLot;   // 0xb8  Wii +0xB4
    EMidLotInstance *field_0xbc; // 0xbc
    EMidLotInstance *field_0xc0; // 0xc0
    EMidLotInstance *field_0xc4; // 0xc4
    EMidLotInstance *field_0xc8; // 0xc8
    EMidLotInstance *field_0xcc; // 0xcc
    EMidLotInstance *field_0xd0[3]; // 0xd0  the constructor clears them with memset
    int field_0xdc;             // 0xdc
    EMidLotInstance *field_0xe0; // 0xe0
    EMidLotInstance *field_0xe4; // 0xe4
    EMidLotInstance *field_0xe8; // 0xe8
    int mClosing;               // 0xec  Wii byte +0xE8; PlayClosingSequence runs once
    int mSnapShot;              // 0xf0  which snapshot is up, 0 to 5
    f32 field_0xf4;             // 0xf4  Wii +0xF0, seconds into the snapshot
    Fader mFader;               // 0xf8  Wii +0xF4
    CELTarget *mCELTarget;      // 0x108 Wii +0x104
    int mOwnsCELTarget;         // 0x10c Wii byte +0x108
    int mPaused;                // 0x110 Wii byte +0x109

    static const u32 kSnapshotSimAnimations[][6];     // 0x491F48
    static const char *kSnapShotPhoneStates[5];       // 0x491F30  Wii's name
    static const u32 kSnapShotBoatAnimations[6];      // 0x4AB048  Wii's name
    static const u32 kCASToCAFPositionMap[6][6];      // 0x4AAF88  Wii's names, all of these
    static const int kSimBoatLocatorBones[6];         // 0x4AB018
    static const f32 kSnapShotIntervalDuration[6];    // 0x4AB030
    static const int kCASSnapShotProps[6][6];         // 0x4AB0E0
    static const EVec3 kMirrorClothingCorners[4];     // 0x50AAE0

    CasSceneDefault();                                 // 0x149A18
    virtual void Update(f32 dt);                       // 0x149AF0
    virtual void Reload();                             // 0x13F860
    virtual u32 MapSimIndexToCrewPosition(u32 index);  // 0x149BF0
    virtual void GetSimOrient(u32 index, EMat4 &orient); // 0x149C58
    virtual int IsClosingSequenceComplete();           // 0x149CF8
    virtual int IsClosingSequenceStarted();            // 0x1436F8
    virtual void PauseSequence();                      // 0x149AD8
    virtual void UnpauseSequence();                    // 0x149AE8
    virtual f32 GetSceneFade();                        // 0x149D38
    virtual EMidLotInstance *GetPropForSim(u32 index); // 0x140228
    virtual int GetPropBoneForSim(u32 index);          // 0x149DB8
    virtual void DrawRoom(ERC *erc, const EMat4 &orient); // 0x13FF40
    virtual int GetMirrorCorners(EVec3 *corners) const; // 0x149B98
    virtual void DoFirstUpdate();                      // 0x149B48
    virtual ~CasSceneDefault();                        // 0x13F720

    void UpdateClosingSnapshot(f32 dt);                // 0x1402F8
    void AdvanceClosingSnapshot();                     // 0x140510  Wii's name
    // Wii: a function, inlined on PS2. Shows one screen of the cell phone, with a sound.
    bool SwitchCellPhone(const char *state)
    {
        if (mCELTarget && mCELTarget->IsLoaded()) {
            _globals.mAptViewer->NewCallFunction(state, 0, 0, 0);
            UIAUDIO::Instance()->PlaySound(0x8db8e11a);
            return true;
        }
        return false;
    }
    void SetMirrorProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane); // 0x149BD0
    void CheckStartFade();                             // 0x149E48

    // 0x4AB068. Wii: kSnapShotSamples, the camera-shutter sound.
    static u32 kSnapShotSamples[5];

    virtual void PlayClosingSequence();               // 0x140120

    // 0x4AAF78. Wii: CAS_DEFAULT_ROOM_ID, the room model this scene loads.
    static u32 CAS_DEFAULT_ROOM_ID;

    virtual int GetRoomID() const;                   // 0x143720  0
    virtual const char *GetAmbientScoreName() const; // 0x143728  "scoreCAS"
    virtual const char *GetSceneName() const;        // 0x143700  "default"
    virtual u32 GetRoomModelId() const;              // 0x143710
};

#endif
