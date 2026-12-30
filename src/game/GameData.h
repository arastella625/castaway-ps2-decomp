#ifndef GAME_GAMEDATA_H
#define GAME_GAMEDATA_H

#pragma interface

#include "common/types.h"
#include "game/animation/QTimer.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"
#include "game/statemachine/ELiveMode.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialogCallback.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"

class BString2;
class ERShader;
class Interaction;
class Neighbor;

// Wii: Player, at GameData +0x98 there (GetPlayer) and +0xC8 here. Its size is not known; the
// copyright flags follow it 0xC bytes later on both builds.
class Player {
public:
    Neighbor *mPrimaryNeighbor; // 0x00  GetPrimaryNeighbor stores its answer. Name ours
    class FlashPiMenu *mPiMenu; // 0x04  Wii GetPiMenu
    class ESimsCam *mCamera; // 0x08  Wii GetCamera

    Player();                        // 0x34E090
    Neighbor *GetPrimaryNeighbor();
    Neighbor *GetSelectedNeighbor(); // 0x34E240, Wii's name
    void Reset(int player); // 0x34E0A0
    ESimsCam *GetCamera() { return mCamera; }
    const struct EVec3 &GetInteractorColor() const; // 0x34E178
    FlashPiMenu *GetPiMenu() { return mPiMenu; }
};

// Wii: HUDTarget. GetHudTransitionTarget is inlined on PS2 (GenericSimCall 0x22). PS2 vtable
// 0x4D3A68; Draw is UIObjectBase's.
class HUDTarget : public UIObjectBase {
public:
    // Wii: the modeless dialog's texts, at HUDTarget +0xB4 there. Names ours.
    struct ModelessDialog {
        int mHasContinue;      // 0x00
        BString2 mText;        // 0x04
        BString2 mTitle;       // 0x08
        BString2 mContinue;    // 0x0c
    };

    int mClockTimer;          // 0x88  Wii +0xA4: Update refreshes the clock every 30 frames. Name ours.
    class MotiveCurveTable *mCurveTable; // 0x8c  Wii +0xA8, ApplyMotiveCurveArray makes it. Name ours.
    u16 mHUDMode;             // 0x90  Wii +0xAC, RequestHUD's first argument. Name ours.
    u16 mHUDSubMode;          // 0x92  Wii +0xAE, its second while the mode is not 0. Name ours.
    f32 field_0x94;           // 0x94  Wii +0xB0
    ModelessDialog *mModeless; // 0x98
    u32 field_0x9c;           // 0x9c
    u32 field_0xa0;           // 0xa0
    u32 field_0xa4;           // 0xa4
    int field_0xa8;           // 0xa8  Wii +0xC4, a byte
    int mHUDEnabled;          // 0xac  Wii +0xC5, a byte: ShowHUD acts only while set. Name ours.
    int mHUDHidden;           // 0xb0  Wii +0xC8: ShowHUD calls the movie only while 0. Name ours.
    int mPlayerHUDState;      // 0xb4  Wii +0xCC: 2 shown, 1 hiding, 0 hidden. Name ours.
    int mTutorialStage;       // 0xb8  Wii +0xD0, the tutorial stage last seen. Name ours.
    u32 mButtonFilter;        // 0xbc  Wii +0xD4; the filter AttachControllers adds. Name ours.
    int mHudTransitionTarget; // 0xc0
    int mHUDParam;            // 0xc4  Wii +0xDC, RequestHUD's third argument. Name ours.
    H2DTarget *mHud;          // 0xc8  Wii +0xE0; CloseMenu reaches the action menu through it

    static class ERFont *m_pFont; // 0x499998, Wii's name: the game's font

    int GetHudTransitionTarget() const { return mHudTransitionTarget; }
    u16 GetHUDMode() const { return mHUDMode; } // Wii's name, inlined on PS2
    void AttachControllers();  // 0x2E1298
    void ReleaseControllers(); // 0x2E1310
    void GotoMainMenu(); // 0x2E1D88
    void CloseMenu(bool a); // 0x2E1BC0; DirectInteractor::SetAutonomous passes false
    // Wii: RequestHUD(short, short, short), between CloseMenu and AddHUDControl in both builds.
    int RequestHUD(s16 mode, s16 subMode, s16 param); // 0x2E1C60
    // Wii's names; the PS2 keeps them in the Wii's order after GetLocalizable.
    void OnPlayerHUDShow();       // 0x2E13D8
    void OnPlayerHUDHide();       // 0x2E1400
    void OnPlayerHUDHideStart();  // 0x2E1420
    void OnHUDShow() const;       // 0x2E14F0, empty
    void OnHUDHideStart() const;  // 0x2E14F8, empty
    void OnHUDHide();             // 0x2E1500, empty
    void InstallHUDIcons();       // 0x2C67D0
    bool ShouldHUDBeVisible() const; // 0x2E1508
    bool ShouldHUDBeVisibleInline() const; // IsMenuAvailable inlines it
    void UpdateActivePlayer(bool attach) const; // 0x2E16A0
    // Wii's names. The action menu gets a submenu, or an entry in the open one.
    void AddMenu(cXObject *object, const BString2 &name, u32 icon, class ERShader *shader); // 0x2E16C8
    void AddMenuItem(cXObject *object, class Interaction *action, const BString2 &name, u32 icon,
                     class ERShader *shader, int a, bool b) const; // 0x2E1800
    void NotifyMenuRemoveObj(cXObject *object); // 0x2E18D8
    void NotifyLotEndOccured();   // 0x2E1990
    void NotifyLotStartOccured(); // 0x2E19B8
    void CompleteMenu();          // 0x2E19E0
    int ShowMenu(bool a);         // 0x2E1A30
    bool IsMenuAvailable() const;  // 0x2E1A90
    HUDTarget();                  // 0x2C5B50
    virtual ~HUDTarget();         // 0x2C6090
    virtual void Update();        // 0x2E15E8
    void UpdateClock() const;     // 0x2C68E0
    // Wii: UpdateTutorialLocks and ShowHUD, which Update inlines on PS2.
    void UpdateTutorialLocksInline();
    void ShowHUDInline();
    // Wii: HideHUD and RequestHUD, which ManageHUD inlines on PS2.
    void HideHUDInline() const;
    int RequestHUDInline(s16 mode, s16 subMode, s16 param);
    // Wii: ManageHUD(s16 instance, s16 operation, s16 player), the HUD-manage primitive's work.
    int ManageHUD(s16 instance, s16 operation, s16 player); // 0x2C6990
    // Wii: AddHUDControl, RemoveHUDControl and ApplyMotiveCurveArray, the HUD add-item
    // primitive's work (TryHUDAddItem). Add writes the new control's ID through the reference.
    int AddHUDControl(s16 type, s16 instance, s16 &control) const; // 0x2E1D30
    int RemoveHUDControl(s16 instance, s16 control) const;         // 0x2E1D58
    int ApplyMotiveCurveArray(u32 namespaceID, s16 curves);        // 0x2C6B48
    // The UI object virtuals pass straight to the player's (game/ui/targets/tsc5/HUDTarget.cpp).
    virtual void SetVariable(const char *name, const char *value); // 0x2E1368
    virtual int GetVariable(const char *name);                   // 0x2E1388
    virtual int GetLocalizable(const char *name);                // 0x2E13A8
    void SetPlayerVariable(const char *name, const char *value); // 0x2C6288, Wii's name
    int GetPlayerVariable(const char *name);                     // 0x2C6440, Wii's name
    int GetPlayerLocalizable(const char *name);                  // 0x2C65E0, Wii's name
};

// Wii: EALTarget, the EA logo movie. A UI object: the EA movie state deletes it virtually.
class EALTarget : public UIObjectBase, public HelpDialogCallback {
public:
    // 0x9C bytes: TheSimsEAMovieState::Startup allocates that much.
    u32 mFilter;  // 0x8c  the button filter the destructor pops. Names ours, all four.
    int mLoaded;  // 0x90  set when the movie asks for EAL_exists
    int mDone; // 0x94  name ours
    int field_0x98; // 0x98

    EALTarget(); // 0x2DCC30
    virtual ~EALTarget(); // 0x2DD1C0
    virtual void SetVariable(const char *name, const char *value); // 0x2DD320
    virtual int GetVariable(const char *name);    // 0x2EABC0, a char *
    virtual int GetLocalizable(const char *name); // 0x2EAC48
    virtual void Update();                        // 0x2EAC70, empty
    int IsDone(); // 0x2EAC78
    // Wii's name.
    void InstallCurrentLanguageLogoShader(); // 0x2DD410
};

// Wii: GameData and its instance _gd. Only what the decompiled code uses is declared.
// game/cas/CasUtils.h has its own view of the same object.
class ERC;

class GameData {
public:
    // Wii: SetGameState(GameData::GameState), inlined on PS2 as a store to _gd + 0;
    // PreGameState::Reset sets 3.
    int mGameState;           // 0x00
    void UnloadPlayerFamilyThumbnails(); // 0x326450, Wii's name
    u32 pad_0x4[0xc];
    // Wii: bytes at +0x34 and +0x35. SystemPreUpdate clears the first and keeps in the second
    // whether the player's controller is missing. Names ours.
    int field_0x34;           // 0x34
    bool mControllerMissing;  // 0x38
    u32 pad_0x3c;
    int field_0x40;           // 0x40  TheSimsMainMenuState::Reset clears it (PS2 only)
    int mFamilyNumber;        // 0x44  Wii +0x38: PrepCreateAFamilyData's argument. Name ours
    // The Create-a-Sim screen while it is up: Wii's CreateASimBaseState stores the new
    // CASTargetTSC6 at _gd+0x3C, and EGlobal::TogglePlayerCheat calls its slot 0x78
    // (AddBonusClothingItem). CASTargetTSC6::Shutdown starts the loading screen when set.
    class CASTargetTSC6 *field_0x48; // 0x48
    class CAFTarget *mCAFTarget; // 0x4c  the Create-a-Family screen, when it opened Create-a-Sim
    HUDTarget *mHudTarget;    // 0x50  Wii +0x44
    H2DTarget *mHud;          // 0x54
    UIObjectBase *field_0x58; // 0x58  Wii +0x4C
    UIObjectBase *mMainMenuUI; // 0x5c Wii +0x50; TheSimsMainMenuState::Shutdown deletes it
    EALTarget *mEALTarget;    // 0x60  Wii +0x54; the EA logo movie
    UIObjectBase *field_0x64; // 0x64  Wii +0x58, the pause menu's screen
    UIObjectBase *field_0x68; // 0x68  Wii +0x5C, a screen opened from it
    // Wii +0x60: the Create-a-Family slots, Neighbor::LoadFromCharacter's argument. Name ours.
    ENeighborhoodCustomChar *mCustomChars; // 0x6c
    u32 pad_0x70;
    // Wii +0x65, a byte: TheSimsEnterMainMenuState::Reset clears it after SetAuthorMode(false).
    int field_0x74;           // 0x74
    int mDrawTopmost;        // 0x78  Wii +0x66 (a byte); StateMachine::DrawTopmost tests it
    // Wii: SetInLevel(bool), inlined on PS2: InLevelBaseState::Reset sets it, Shutdown clears it.
    int mInLevel;             // 0x7c  Wii +0x67, a byte
    // Wii +0x68, a byte: InLevelBaseState::Draw draws the game states while it is set, and
    // LiveModeChangeHouseStateMachine::Reset clears it. Name ours.
    int mDrawGameStates;      // 0x80
    int field_0x84;           // 0x84  Wii +0x69, a byte; ELiveMode::QuitToMainMenu sets it
    int field_0x88;           // 0x88  Wii +0x6A, a byte; ChangeHouseUnloadHouse::Reset sets it
    int field_0x8c;           // 0x8c  Wii +0x6B, a byte: a house's load ends early while it is set
    int field_0x90;           // 0x90  Wii +0x6C, a byte; TheSimsMainMenuState::Reset clears it
    int field_0x94;           // 0x94  Wii +0x6D, a byte; GamePlayReset clears it
    int mChangeHouseFlag;     // 0x98  Wii +0x6e (a byte); ChangeHouseDemolishHouse::Reset clears it
    // Wii +0x70, _gd's ELiveMode: its constructor sets it, its destructor clears it.
    ELiveMode *mLoadInfo;     // 0x9c
    int field_0xa0;           // 0xa0  Wii +0x74, a byte; ChangeHouseLoadHouse::Update sets both
    int field_0xa4;           // 0xa4  Wii +0x78
    int mInitialSimSelection; // 0xa8
    int mSelectedFamily;      // 0xac  Wii: GetSelectedFamily
    u32 pad_0xb0[2];
    bool mG2DShown;           // 0xb8  Wii +0x8C, a byte; G2DTarget's destructor clears it. Name ours.
    int field_0xbc;           // 0xbc  Wii +0x90; CLPTarget::Update acts only when it is 1 or 2
    int mAuthorMode;          // 0xc0  Wii: IsAuthorMode
    int mBuildBuyMode;        // 0xc4  Wii: IsBuildBuyMode
    Player mPlayer;           // 0xc8  Wii +0x98
    // Wii +0xA4: CopyrightFadeIn, inlined on PS2 (StartScreenStartState::Startup), clears
    // bits 1 to 3 and sets bit 0. Name ours.
    int mCopyrightFlags;      // 0xd4
    // Wii +0xA8: CopyrightDraw draws the copyright line with it as the alpha, and only while
    // it is above 0. Name ours.
    f32 mCopyrightAlpha;      // 0xd8
    QTimer mCopyrightTimer;   // 0xdc  Wii +0xAC: how long the copyright line has been up. Name ours.
    // PS2 only: bits SetFlag and ClearFlag set and clear; the save and load screens set and
    // clear bit 1. What reads it isn't known. Names ours.
    int mFlags;               // 0xe4
    int mBuildBuyPlayer;      // 0xe8  Wii +0xB8, -1 for none. Name ours.

    Player *GetPlayer() { return &mPlayer; }
    // Wii: GetPlayerCamera, inlined on PS2 (PlaceManipulator::OnStart).
    FlashPiMenu *GetPlayerPiMenu() { return mPlayer.GetPiMenu(); } // Wii's name
    ESimsCam *GetPlayerCamera() { return mPlayer.GetCamera(); }
    bool HasFlags() const;        // 0x3499E8  name ours
    int GetSelectedFamily() const { return mSelectedFamily; }
    void SetBuildBuyMode(bool on) { mBuildBuyMode = on; } // Wii's name
    int IsAuthorMode() const { return mAuthorMode; }
    // Wii: SetAuthorMode(bool), inlined on PS2 (TheSimsEnterMainMenuState::Reset).
    void SetAuthorMode(bool on) { mAuthorMode = on; }
    int GetInitialSimSelection() const { return mInitialSimSelection; }
    void SetInitialSimSelection(int id) { mInitialSimSelection = id; }
    void CopyrightFadeIn() { mCopyrightFlags = (mCopyrightFlags & ~0xEu) | 1; }
    // Wii's names, inlined on PS2 (StartScreenStartState::Update).
    bool CopyrightIsFadeOut() const { return (mCopyrightFlags >> 1) & 1; }
    bool CopyrightIsFadedIn() const { return (mCopyrightFlags >> 2) & 1; }
    bool CopyrightIsFadedOut() const { return (mCopyrightFlags >> 3) & 1; }
    inline bool CopyrightUpLongEnough() const;
    void CopyrightFadeOut() { mCopyrightFlags = (mCopyrightFlags & ~0xDu) | 2; }
    // Wii writes these calls out in each state that shows the copyright line. Name ours.
    inline void CopyrightUpdate();
    bool CopyrightUpdate(f32 seconds);  // 0x349A68  Wii's name
    void CopyrightDraw(class ERC *erc); // 0x349B98
    // Wii's name: the shader id of the Sims 2 logo for the current language.
    u32 GetLocalizedSims2Logo() const; // 0x349CB8
    // Wii's name: the EA logo movie's id for the current language and video mode.
    u32 GetLocalizedEAMovie() const; // 0x349D68
    void SetBlackGraphicsBackgroundColor() const; // 0x349E38
    void SetUglyGraphicsBackgroundColor() const;  // 0x349E80
    // Wii's name; CreateASimBaseState::Reset calls it at the same place, with (0, 8).
    void StageInitTiming(const float *timing, int count) const; // 0x328A40
    // Wii's name; InLevelCreateASimState::Reset calls it at the same place.
    void PrepareSimData(int neighborId, int a); // 0x326530
    // Wii's name; PreGameCreateAFamilyState::Reset passes it _globals +0x470.
    void PrepCreateAFamilyData(int a); // 0x326778
    // Wii's name; TheSimsMainMenuState::Reset calls it where the Wii does.
    void GamePlayReset(); // 0x349688
    void SetGameState(int state) { mGameState = state; }
    // Wii: SetSelectedFamily, inlined on PS2 (PreGameSetupState::Startup).
    void SetSelectedFamily(int family) { mSelectedFamily = family; }
    // Wii's names; PreGameState::Update and the other staged states call them in its order.
    void StageStartFrame() const;                                   // 0x349EE8
    void StageEndFrame(const char *name, int from, int to) const;   // 0x328C40
    void StageEnd(const char *name, const char *next, bool a) const; // 0x349F38
    // Wii's names; NeighborhoodState::Update calls the three in this order.
    void UseConfigOptions() const; // 0x349EC8
    void PlayerEnterHouse();       // 0x326658
    void GotoLiveMode() const;     // 0x349A30
    // Wii's names from here.
    void GamePlayShutdown() const;        // 0x349660
    void LoadDefaultNeighborhood() const; // 0x326200
    void LoadSavedNeighborhood() const;   // 0x3496D0
    void LoadPlayerFamilyThumbnails(bool a); // 0x3262C0
    void ReplaceSimData(int id, bool a, int slot, int member); // 0x349720
    void SetInitialSimSelectionFromSimulator(); // 0x3497D0
    // Wii's name. Returns 0 when it made a new description, 1 when it copied into one.
    int SaveSimDescriptionToNeighbor(class Neighbor *neighbor, class CasSimDescription &description); // 0x349850
    int SaveCreateAFamily(bool newGame, int slot); // 0x349920
    // Wii's names: TheSimsStateMachine's Update and Draw call them where the Wii does.
    bool SystemPreUpdate();                // 0x327FF8
    bool SystemPreDraw(ERC *erc);          // 0x328510
    void SystemPostDraw(ERC *erc) const;   // 0x3287B8
    void SetFlag(int bit);   // 0x3499F8  PS2 only; the list's SystemPreDraw is wrong
    void ClearFlag(int bit); // 0x349A10
    int StoreCreateAFamilyDataNewGame(int slot);   // 0x326A90
    int StoreCreateAFamilyDataExistingGame();      // 0x327608
    int GotoXamMode(int mode, int lot, int level) const; // 0x349FC0
    int CustomUiMode(int mode) const;     // 0x34A0A8
    int SetBuildBuyPlayer(int player);    // 0x34A108  returns the old one
    void StageOutputActualTimes(const char *name) const; // 0x349F90
};
extern GameData _gd;

class CasSimDescription;

// Wii: GetSaveFileVersion, inlined on PS2. The variable's name is ours.
extern int g_SaveFileVersion; // 0x4924C0
inline int GetSaveFileVersion() { return g_SaveFileVersion; }

// Wii: _iVideoMode; GetLocalizedEAMovie's default case tests it against 1.
extern int _iVideoMode; // 0x500638

#endif
