#ifndef GAME_GAMEDATA_H
#define GAME_GAMEDATA_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

class BString2;
class ERShader;
class Interaction;
class Neighbor;

class Player {
public:
    Neighbor *GetPrimaryNeighbor();
};

// Wii: ActionMenu, the interaction menu (the Flash movie tsc5_interaction_menu). See
// docs/formats/ui.md.
class ActionMenu {
public:
    u8 pad_0x0[0x1cc];
    int mHarvestCount; // 0x1cc  the movie's IMU_count, shown by imuShowCount

    void SetupHarvestCount(int count);
    void SetBackdrop(bool on); // 0x2E04C8
};

// Wii: H2DTarget, the in-game HUD. Wii reaches it at _gd +0x48, PS2 at +0x54.
class H2DTarget {
public:
    u32 pad_0x0[0x24];
    ActionMenu *mActionMenu; // 0x90  Wii +0xAC
    u32 pad_0x94[0x71];
    int mGameOver;           // 0x258

    // Wii: TriggerGameOver, inlined on PS2.
    void TriggerGameOver() { mGameOver = 1; }
    void RelationshipChangeOccured(int change);
    int CountModelessDialogs();
    void CleanupModelessDialogs();

    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID) const;
};

// Wii: HUDTarget. GetHudTransitionTarget is inlined on PS2 (GenericSimCall 0x22).
class HUDTarget {
public:
    u32 pad_0x0[0x2f];
    u32 mButtonFilter;        // 0xbc  Wii +0xD4; the filter AttachControllers adds. Name ours.
    int mHudTransitionTarget; // 0xc0

    int GetHudTransitionTarget() const { return mHudTransitionTarget; }
    void AttachControllers();  // 0x2E1298
    void ReleaseControllers(); // 0x2E1310
    void GotoMainMenu(); // 0x2E1D88
    // Wii: ManageHUD(s16 instance, s16 operation, s16 player), the HUD-manage primitive's work.
    int ManageHUD(s16 instance, s16 operation, s16 player); // 0x2C6990
    // Wii: AddHUDControl, RemoveHUDControl and ApplyMotiveCurveArray, the HUD add-item
    // primitive's work (TryHUDAddItem). Add writes the new control's ID through the reference.
    int AddHUDControl(s16 type, s16 instance, s16 &control) const; // 0x2E1D30
    int RemoveHUDControl(s16 instance, s16 control) const;         // 0x2E1D58
    int ApplyMotiveCurveArray(u32 namespaceID, s16 curves);        // 0x2C6B48
    // The UI object virtuals pass straight to the player's (game/ui/targets/tsc5/HUDTarget.cpp).
    void SetVariable(const char *name, const char *value);       // 0x2E1368
    int GetVariable(const char *name);                           // 0x2E1388
    int GetLocalizable(const char *name);                        // 0x2E13A8
    void SetPlayerVariable(const char *name, const char *value); // 0x2C6288, Wii's name
    int GetPlayerVariable(const char *name);                     // 0x2C6440, Wii's name
    int GetPlayerLocalizable(const char *name);                  // 0x2C65E0, Wii's name
};

// Wii: EALTarget, the EA logo movie. A UI object: the EA movie state deletes it virtually.
class EALTarget : public UIObjectBase {
public:
    int IsDone(); // 0x2EAC78
};

struct LoadInfo {
    u32 pad_0x0[4];
    int field_0x10; // 0x10  GenericSimCall 9 clears it
};

// Wii: GameData and its instance _gd. Only what the decompiled code uses is declared.
// game/cas/CasUtils.h has its own view of the same object.
class GameData {
public:
    u32 pad_0x0[0x14];
    HUDTarget *mHudTarget;    // 0x50  Wii +0x44
    H2DTarget *mHud;          // 0x54
    UIObjectBase *field_0x58; // 0x58  Wii +0x4C
    UIObjectBase *mMainMenuUI; // 0x5c Wii +0x50; TheSimsMainMenuState::Shutdown deletes it
    EALTarget *mEALTarget;    // 0x60  Wii +0x54; the EA logo movie
    u32 pad_0x64[5];
    int mDrawTopmost;        // 0x78  Wii +0x66 (a byte); StateMachine::DrawTopmost tests it
    u32 pad_0x7c[7];
    int mChangeHouseFlag;     // 0x98  Wii +0x6e (a byte); ChangeHouseDemolishHouse::Reset clears it
    LoadInfo *mLoadInfo;      // 0x9c
    u32 pad_0xa0[2];
    int mInitialSimSelection; // 0xa8
    int mSelectedFamily;      // 0xac  Wii: GetSelectedFamily
    u32 pad_0xb0[4];
    int mAuthorMode;          // 0xc0  Wii: IsAuthorMode
    int mBuildBuyMode;        // 0xc4  Wii: IsBuildBuyMode
    Player mPlayer;           // 0xc8

    Player *GetPlayer() { return &mPlayer; }
    int GetSelectedFamily() const { return mSelectedFamily; }
    int IsAuthorMode() const { return mAuthorMode; }
    void SetInitialSimSelection(int id) { mInitialSimSelection = id; }
    void SetBlackGraphicsBackgroundColor() const; // 0x349E38
    void SetUglyGraphicsBackgroundColor() const;  // 0x349E80
};
extern GameData _gd;

#endif
