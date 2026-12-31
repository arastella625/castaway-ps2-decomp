#ifndef COMMON_EGLOBAL_H
#define COMMON_EGLOBAL_H

#include "common/types.h"
#include "base/core/ewcs.h"

class ERQuickdata;
class FTilePt;
template <class T> struct VECTOR;
namespace Level {
struct LevelData;
struct LightingSequence;
struct WorldData;
}

// Wii: ELocString, a localised string, with __opPCUs__10ELocStringCFv to read it. On PS2
// it is one pointer, returned in a register, and reading it checks that pointer for null.
// The entry it points at starts with the characters; the entry's name is ours.
struct ELocEntry {
    const u16 *characters; // 0x00
};

class ELocString {
public:
    const ELocEntry *entry; // 0x00

    operator const u16 *() const { return entry != 0 ? entry->characters : 0; }
};

// A row of the RelationshipTable quickdata, found by id (EGlobal::GetRelationshipTableRow).
// UserDataSaveLoad::DoStream copies the two strings into a Sim description's first and last
// names (Wii and PS2 both), which names them.
struct RelationshipTable {
    u32 mId;              // 0x00
    u32 mShaderId;        // 0x04  the character's picture (ObjSelector::GetThumbnail). Name ours
    // R2LTarget::ChangeSelection shows these two; names ours.
    u32 mPicture;           // 0x08  a shader, or 0 for the Sim's own thumbnail
    ELocString mDescription; // 0x0c
    ELocString mFirstName; // 0x10
    ELocString mLastName;  // 0x14
};

// Wii: EGlobal and its instance _globals. Only what the decompiled code uses is declared.
class EGlobal {
public:
    // Wii's names.
    void LoadSelectorData(class ObjSelector *selector, bool a) const; // 0x34AED8
    void UnloadSelectorData(class ObjSelector *selector) const;       // 0x34AFB8

    enum { kNumPlayerCheats = 24 };
    // PlayerCheats::Capture reads these three: the buttons any cheat uses, each cheat's sequence
    // of up to six buttons and the buttons in it.
    u16 mAllPlayerCheatsMask;                          // 0x000
    u16 mPlayerCheatsSequences[kNumPlayerCheats][6];   // 0x002
    u16 mPlayerCheatsMasks[kNumPlayerCheats];          // 0x122
    int mPlayerCheats;         // 0x154  Wii ClearPlayerCheats
    int mGameStateId;          // 0x158  Wii too, a GameStateId; BeginSaveGame tests it for 1
    f32 field_0x15c;           // 0x15c  two floats SetCurHouse gives EHouse's constructor
    f32 field_0x160;           // 0x160
    // ESimsApp::SetNghName sets it: 10 for Island02.ngh, 20 for Island03.ngh, else 0. Name ours.
    int field_0x164;           // 0x164
    int mCasMode;              // 0x168  CasMediator::GetCasMode, set by StartupMediator. Name ours.
    class AptViewer *mAptViewer; // 0x16c  the Flash player; UIObjectBase's filter helpers use it
    u8 field_0x170[0x4];       // 0x170
    class cXPerson *mPlayerPerson; // 0x174  Wii: the Sim InventoryItems::GetTribeInventory asks
    class EHouse *mHouse;      // 0x178
    int field_0x17c;           // 0x17c  Wii too: ISimsObjectModel::Draw draws no highlight while set
    class ESimsCam *mCam;      // 0x180  Wii too: SetCam; ChangeHouseUnloadHouse::Reset clears it
    // Wii: GetFloorSet, the floor tiles FloorPainter offers (FloorPainter::OnCreate).
    VECTOR<class FloorTile *> *mFloorSet; // 0x184
    VECTOR<class WallTile *> *mWallSet; // 0x188  GetWallIndex. Name ours
    u8 field_0x18c[0x4];       // 0x18c
    // Wii too: SetCameraDirector stores it here, not in the +0x1D0 everything else reads.
    class CameraDirector *field_0x190; // 0x190
    ERQuickdata *field_0x194;  // 0x194  0xA173A1EE, from LoadIntroRequirements
    // The game's string and house tables (HouseData, NewUIStrings, PDAStrings,
    // RelationshipTable, MemCardStrings); the name is ours.
    ERQuickdata *mGameQuickdata; // 0x198
    // The sprite tables (SpriteIdToResIdNode); the name is ours.
    ERQuickdata *mSpriteQuickdata; // 0x19c
    u8 field_0x1a0[0x8];       // 0x1a0
    ERQuickdata *casQuickdata; // 0x1a8  the Create-a-Sim quickdata once it is loaded
    // The world's tables (WorldData, LevelLightingSequence); the name is ours.
    ERQuickdata *mLevelQuickdata; // 0x1ac
    class ERShader *mDefaultShader; // 0x1b0  Wii too: what a state's Draw selects first. Name ours.
    u8 field_0x1b4[0x4];       // 0x1b4
    // Wii +0x1B8 too: the font GameData::CopyrightDraw draws the copyright line with.
    class ERFont *mFont;       // 0x1b8
    u8 field_0x1bc[0x4];       // 0x1bc
    class ESpriteRenderMan *mSpriteRenderMan; // 0x1c0  ObjectModule::KillAllObjects, Wii +0x1C0 too
    class EPictureInPicture *mPictureInPicture; // 0x1c4  ELiveMode::Update. Name ours
    // Wii +0x1C8 too: TheSimsEnterMainMenuState::Reset stops its rumble when it is set.
    class EVibrate *mVibrate;  // 0x1c8
    class ECheats *mCheats;    // 0x1cc  LoadPreGlobalRequirements makes it. Name ours
    class CameraDirector *mCameraDirector; // 0x1d0  GenericSimCall 0x2A
    u8 field_0x1d4[0x4];       // 0x1d4
    class UIQDTarget *mQuickdataTarget; // 0x1d8  LoadIntroRequirements makes these. Names ours
    class UIDBTarget *mDatabaseTarget;  // 0x1dc
    class UIRouter *mRouter;   // 0x1e0  KPKTarget sends it "next" and "prev"
    class UIAUDIOTarget *mAudioTarget;  // 0x1e4  name ours, as is the next
    class UIAnalog *mAnalog;            // 0x1e8
    // O2TTarget::ShowHelp: Wii calls IsG2DActive and IsG2DSpawned on _globals+0x1EC, and
    // PS2 reads the same two flags (+0x8C, +0x88) through the same offset.
    class G2DTarget *mG2D;     // 0x1ec
    class UIScreenManager *mScreenManager; // 0x1f0  INGTarget::Update
    class EdithDialogPrimitive *mEdithDialog; // 0x1f4  cXObject::TryDialog. Name ours
    class OptionsRecon *mOptionsRecon; // 0x1f8  GenericSimCall 0x32
    u8 field_0x1fc[4];         // 0x1fc
    int mTransitionType;       // 0x200
    int mPreviousLot;          // 0x204
    // Wii: GetTransitionID and SetTransitionID, the way between lots the Sims are taking (0 for
    // none). LotManager::PerformLotToLotTransition clears it.
    int mTransitionID;         // 0x208
    int mFastForwardEnable;    // 0x20c  Wii: SetFastForwardEnable. DirectInteractor::Update clears
                               //        it for a frame in which the left stick moved
    // H2DTarget::ToggleHutObjectTransparency steps it 0, 1, 2, 0. Name ours.
    int mHutTransparency;      // 0x210
    f32 mCameraAngle;          // 0x214  degrees (cXPerson::TryLookTowards). Name ours
    // Globs::pEORCheats points here (LoadPreGlobalRequirements; Wii +0x220). Also cheats
    // BOOT2, VER, VMODE, TEXT_TEST_STRING. Name ours.
    u8 mEORCheats[0x13c];      // 0x218
    // From 0x354 the debug cheats. ECheats::Init (0x3119A8) builds one lookup per cheat with
    // its name, a help string, a type and the address of its field in _globals; each name
    // below is the cheat's own, in our spelling. Type 2 (all the bools) is the common one:
    // Wii keeps those as bytes, PS2 as 4-byte bools. Type 3 is a byte, type 1 an
    // int, type 8 the two "seconds" values (int or float, unproven).
    int mCheatVersion;                  // 0x354  cheat_version, type 1
    u8 field_0x358[0x4];                // 0x358
    u8 mOverrideNghTutorialStage;       // 0x35c  override_ngh_tutorial_stage, type 3
    u8 mOverrideNghTutorialHouse;       // 0x35d  override_ngh_tutorial_house, type 3
    u8 field_0x35e[0x2];                // 0x35e
    bool mEnableDisplayAnimNames;       // 0x360  enable_display_anim_names
    bool mEnableAnimPreloadChecks;      // 0x364  enable_anim_preload_checks
    bool mDontCheckSavegameVersion;     // 0x368  dont_check_savegame_version
    bool mEnable3dWallFade;             // 0x36c  enable_3d_wall_fade
    bool mDisplayPerformanceMetrics;    // 0x370  display_performance_metrics
    bool mDisplayTextBoundaries;        // 0x374  display_text_boundaries
    bool mDisplayMotiveValues;          // 0x378  display_motive_values
    bool mDisableEdithDialogs;          // 0x37c  disable_edith_dialogs
    bool mEnableModalDialogTimeout;     // 0x380  enable_modal_dialog_timeout
    bool mDisableObjectHighlighting;    // 0x384  disable_object_highlighting
    bool mEnableAllLotsOnMap;           // 0x388  enable_all_lots_on_map
    bool mMuxWin32EmulatesXboxButtons;  // 0x38c  mux_win32_emulates_xbox_buttons
    bool mMuxWin32EmulatesNgcButtons;   // 0x390  mux_win32_emulates_ngc_buttons
    bool mMuxWin32EmulatesPs2AsiaButtons; // 0x394  mux_win32_emulates_ps2asia_buttons
    bool mEnableFlashBoundingBoxes;     // 0x398  enable_flash_bounding_boxes
    bool mEnableFlashDebugMessages;     // 0x39c  enable_flash_debug_messages
    bool mEnableAptDebugger;            // 0x3a0  enable_apt_debugger
    bool mEnableHddSupport;             // 0x3a4  enable_hdd_support
    u8 mSkipToLot;                      // 0x3a8  skip_to_lot, type 3; 255 for none
    u8 field_0x3a9[0x3];                // 0x3a9
    bool mWantsAndFearsLogAutocapture;  // 0x3ac  wants_and_fears_log_autocapture
    bool mEnableCharacterDiagnostics;   // 0x3b0  enable_character_diagnotics (sic)
    bool mEnableBuildPastFireCode;      // 0x3b4  enable_build_past_fire_code
    bool mSkipAssertWaitForButton;      // 0x3b8  skip_assert_waitforbutton
    // ECheats::Init then stores its inverse into the options (OptionsRecon +8).
    bool mDefaultVibrationOff;          // 0x3bc  default_vibration_off
    bool mSequenceLots;                 // 0x3c0  sequence_lots
    int mSequenceLotsMinSec;            // 0x3c4  sequence_lots_min_sec, type 8
    int mSequenceLotsMaxSec;            // 0x3c8  sequence_lots_max_sec, type 8
    bool mSequenceLotsFF;               // 0x3cc  sequence_lots_ff
    bool mForceAutoSkinChange;          // 0x3d0  force_auto_skin_change
    bool mShowMissingAssets;            // 0x3d4  show_missing_assets
    bool mEnableOverride;               // 0x3d8  enable_override (the .r resource files)
    bool mEnableAllInteractors;         // 0x3dc  enable_all_interactors
    bool mDisablePetWantsBalloons;      // 0x3e0  disable_pet_wants_balloons
    bool mEnablePlayerSelectablePets;   // 0x3e4  enable_player_selectable_pets
    bool mDisablePassiveInfluence;      // 0x3e8  disable_passive_influence
    bool mDisablePIMFJH;                // 0x3ec  disable_PI_MFJH
    bool mDisablePIAllButMFJH;          // 0x3f0  disable_PI_AllButMFJH
    bool mMotiveDeltaLogging;           // 0x3f4  motive_delta_logging
    bool mEnableUnevenTerrain;          // 0x3f8  enable_uneven_terrain
    bool mEnableIK;                     // 0x3fc  enable_ik
    bool mDisableAdditionalRaycasting;  // 0x400  disable_additional_raycasting
    bool mEnableMidlotFadeFlags;        // 0x404  enable_midlot_fade_flags
    bool mEnableFreeItems;              // 0x408  enable_free_items
    bool mShowSelectorNames;            // 0x40c  show_selector_names
    bool mEnableClothingCatalog;        // 0x410  enable_clothing_catalog
    // Cheat enable_all_objects_moveable (kept as int under its old name: code uses it).
    int field_0x414;           // 0x414  when set, UserCanDelete allows anything
    u8 field_0x418[0x4];                // 0x418
    bool mIgnoreDamage;                 // 0x41c  ignore_damage
    u8 field_0x420[0x4];                // 0x420
    // Read by M2MTarget::OnSaveLoadFailed and CHouseSelectMap (constructor, Update, Draw).
    bool mEnableNewMainMenu;            // 0x424  enable_new_main_menu (the TSC6 main menu)
    bool mEnableDefaultAsMale;          // 0x428  enable_default_as_male
    bool mEnableSimNpcEditing;          // 0x42c  enable_sim_npc_editing
    bool mEnableCasIconEditing;         // 0x430  enable_cas_icon_editing
    bool mEnableCasExtraDebugInfo;      // 0x434  enable_cas_extra_debug_info
    bool mEnableCasTweakUI;             // 0x438  enable_cas_tweak_ui
    bool mDisableShowerCurtain;         // 0x43c  disable_shower_curtain
    bool mEnableCas;                    // 0x440  enable_cas
    bool mDisableSlideShow;             // 0x444  disable_slide_show
    // Cheat display_game_assets_in_cas (kept as int under its old name: code uses it).
    int useGameStateTextures;  // 0x448  when set, texture ids are rehashed with "_GAME"
    bool mEnableSound;                  // 0x44c  enable_sound
    bool mForceSyncHeadRevisionQdata;   // 0x450  force_sync_head_revision_qdata
    // TheSimsEAMovieState::Startup skips to state 5 when 0x454 or 0x45C is set (Wii bytes
    // 0x3B0 and 0x3B2); the command-line options -nomovies and -test_NGC set 0x454 to 0x460.
    bool mSkipStartupMovies;            // 0x454  skip_startup_movies
    bool mSkipIntroMovie;               // 0x458  skip_intro_movie
    bool mSkipMaxisLogo;                // 0x45c  skip_maxis_logo
    bool mSkipStartScreen;              // 0x460  skip_start_screen
    bool mSkipLotIntro;                 // 0x464  skip_lot_intro
    bool mJuiceDisable;                 // 0x468  juice_disable
    bool mShowFireCodeValues;           // 0x46c  show_fire_code_values
    // Not a cheat. Stored by PreGameState::Update, M2MTarget::Update and
    // CasSimDescription::ClearSim; read by ~Neighborhood and by
    // PreGameCreateAFamilyState::Reset, which passes it to GameData (0x326778). Meaning open.
    int field_0x470;                    // 0x470
    u8 field_0x474[0x8];                // 0x474
    // Set by cXObject::TransitionToNewHouse for the transition type given: Wii keeps them
    // as bytes at 0x3cc to 0x3d8, PS2 as words.
    int field_0x47c;           // 0x47c  type 3, and type 5
    int field_0x480;           // 0x480  type 2, with the HUD's GotoMainMenu
    int field_0x484;           // 0x484  other types
    int field_0x488;           // 0x488
    int field_0x48c;           // 0x48c  every type but 2 and 3
    int mTransitionLot;        // 0x490  the lot for type 5, 1 otherwise
    int field_0x494;           // 0x494  Wii +0x3DC, a byte: LiveModeInitState::Update pauses for it
    u8 field_0x498[0x4];       // 0x498
    int mAptTime;              // 0x49c  the milliseconds AptViewer::UpdateAll has given Flash. Name ours
    int field_0x4a0;           // 0x4a0  Wii +0x3E4, a byte; CreateASimBaseState::Update clears it
    // Wii: SetListenFlag(bool), a byte at +0x3E5 there; TheSimsStartScreenStateMachine::Reset sets it.
    int mListenFlag;           // 0x4a4
    u8 field_0x4a8[0x10];      // 0x4a8
    // Wii +0x3F8, a byte: while it is set, TheSimsMainMenuState::Reset skips the game-play
    // reset and the main menu's set-up. M2MTarget::ReturnFailureDestination sets it
    // when a failed save or load came from MEM_source 8 or 10. Meaning open.
    int field_0x4b8;           // 0x4b8
    u32 pad_0x4bc;
    int field_0x4c0;           // 0x4c0  Wii +0x3FA, a byte: ELiveMode skips the intro camera while set
    int field_0x4c4;           // 0x4c4  GenericSimCall 0x25 sets it to t0 != 0
    s16 mTransitioningNeighbor; // 0x4c8

    int GetTransitioningNeighborID() const { return mTransitioningNeighbor; }
    int GetTransitionID() const { return mTransitionID; }
    void SetTransitionID(int way) { mTransitionID = way; }
    // Wii: ClearPlayerCheats, SetUIUpdateEnable and SetUIDrawEnable, inlined on PS2. The two
    // flags are globals, words on PS2 (bytes on Wii).
    EGlobal(); // 0x328EC0
    void InitPlayerCheats(); // 0x32BB60
    void ClearPlayerCheats() { mPlayerCheats = 0; }
    // Wii's names, inlined on PS2 (PlayerCheats::Capture).
    u16 GetAllPlayerCheatsMask() const { return mAllPlayerCheatsMask; }
    u16 GetPlayerCheatsMask(int cheat) const { return mPlayerCheatsMasks[cheat]; }
    u16 GetPlayerCheatsSequence(int cheat, int i) const { return mPlayerCheatsSequences[cheat][i]; }
    int IsUIDrawEnabled() const;
    void SetListenFlag(bool on) { mListenFlag = on; }
    // Wii: InNPCEditorBasedToolMode, inlined on PS2 (PreGameSetupState::Startup).
    bool InNPCEditorBasedToolMode() const { return mEnableSimNpcEditing || mEnableCasIconEditing; }
    void SetAuthorModeCheats();      // 0x34A268  Wii's name
    static void SetupSubstitutionStrings(); // 0x329C38  Wii's name; the caller passes no object
    void LoadIntroRequirements();    // 0x329198  Wii's name
    u32 GetGameFontID() const;       // 0x34A280  Wii's name
    void LoadPreGlobalRequirements(); // 0x34A290  Wii's name
    void SetCurHouse(int lot);      // 0x34A300  Wii's name
    void Reset();                   // 0x32A098  Wii's name
    void DestroyInstance(class IBaseSimInstance **instance); // 0x34AC28  Wii's name
    void AllocInstance(class cXObject *object);              // 0x34ACE8  Wii's name
    void ClearCurHouse();            // 0x34A3B8  Wii's name
    void GetNghFamilyName(class BString2 &name) const; // 0x34AA48  Wii's name
    int GetWallIndex(const class WallTile *tile) const; // 0x34AB58  Wii's name
    void RecalcHouse();              // 0x34B0D8  Wii's name (House::RefreshHouse)
    bool IsPlayerCheatOn(int cheat) const; // 0x34B390, bit `cheat` of mPlayerCheats
    void TogglePlayerCheat(int cheat);     // 0x32B9F8  Wii's name
    // IsPlayerCheatOn as TogglePlayerCheat inlines it; Wii calls the function there.
    bool IsPlayerCheatOnInline(int cheat) const
    {
        int mask = 1 << cheat;
        return (mPlayerCheats & mask) != 0;
    }
    void SetUIUpdateEnable(int enable) const;
    void SetUIDrawEnable(int enable) const;
    void SetSelectedPerson(class cXPerson *person);
    ELocString GetNewUIString(const char *name, const char *a);
    // GetNewUIString's body, defined inline in game/NewUIStrings.h for the callers that inline it.
    ELocString GetNewUIStringInline(const char *name, const char *a);
    // Wii's name: the text of a "GS<nn>" gender string, the first or second column by the flag;
    // the deprecated-string message when the name is not one.
    ELocString GetGenderString(const char *name, bool a); // 0x32A890
    // Wii's name: the text of a want or fear item, found by category and item id.
    ELocString GetWantFearCategoryString(int category, int item); // 0x32AA20
    // The quickdata lookups, in the Wii's order, which PS2 keeps. A string lookup gives
    // _emptyString for a null name or a missing row.
    ELocString HouseNameText(const char *name); // 0x34A4B8, Wii's name
    // Wii: two functions; inlined on PS2 (HUDTarget::GetPlayerLocalizable).
    bool IsTransitionLoad(int type)
    {
        switch (type) {
        case 3:
        case 4:
            return true;
        default:
            return false;
        }
    }
    bool IsTransitionLoad() { return IsTransitionLoad(mTransitionType); }
    u32 GetHouseLevelId(const char *name);       // 0x34A520
    u32 GetHouseGrassShaderId(const char *name); // 0x34A580
    const Level::LightingSequence *GetHouseLightingSequence(int house) const; // 0x34A5E0
    const Level::LightingSequence *GetDefaultLightingSequence() const;        // 0x34A678
    const Level::LevelData *GetLevelData(int house) const;                    // 0x34A6D0
    const Level::WorldData *GetWorldData() const;                             // 0x34A7D0
    ELocString GetPDAString(const char *name);  // 0x34A8F8, Wii's name
    const RelationshipTable *GetRelationshipTableRow(u32 id); // 0x34A958
    ELocString GetMemCardString(const char *name);           // 0x34A9E8
    class E3DWindow *GetWin();                 // 0x34A420
    class cXPerson *GetSelectedPerson() const; // 0x34ABB0, returns mPlayerPerson
    // Wii's name: the next Sim after this one that the player can select.
    class cXPerson *FindNextSelectablePerson(class cXPerson *person, bool a); // 0x32AD88
    void AdvanceSelectedPerson();              // 0x34ABC8  Wii's name, by ObjectModule's wrapper
    // Wii: GetCursorPosAsFtile, the player's cursor as a tile position.
    void GetCursorPosAsFtile(FTilePt &tile); // 0x32B438
    // Wii: ConvertSpriteIdToResId, the sprite table's row for a sprite id, or null.
    const struct SpriteIdToResIdNode *ConvertSpriteIdToResId(u32 spriteId); // 0x34AE88
    void UpdateSpriteRenderer(class SpriteSlot *slot); // 0x34AE40  Wii's name
    // Wii: AllocSpriteRenderer, called for each sprite slot an object gets.
    class ESpriteRender *AllocSpriteRenderer(class cXObject *object); // 0x34AD90
    void AllocPersonInstance(class cXPerson *person) const; // 0x32B528  Wii's name
    void FreeSpriteRenderer(class cXObject *object);  // 0x34AE00  Wii's name: marks its sprites
    // Wii: CheckForZeroExtentOverride, whether something on the tile stops the object.
    int CheckForZeroExtentOverride(const class cXObject *object) const; // 0x34B200
    int CheckForZeroExtentOverride(const class CTilePt &tile, const class cXObject *object) const; // 0x34B188
    // Wii: TraceStallTimer, empty on both (a profiling marker with a label).
    void TraceStallTimer(char *label); // 0x34B3F0
    // Wii: SetStartStallTimer, empty on both, like TraceStallTimer.
    void SetStartStallTimer(); // 0x34B3E8
    // Wii: GetPlayerCheats, the player cheats' bits.
    int GetPlayerCheats() const; // 0x34B388
    // Wii: GetLiveModeMenuUIString(name); both builds return the empty string.
    ELocString GetLiveModeMenuUIString(const char *name) const; // 0x34A4A8
    // Wii: SetDefaults, run by BGExec_SetDefaults on the background thread.
    void SetDefaults(); // 0x329890
    // Wii's names from here on.
    void SetCam(class ESimsCam *cam);                        // 0x34A440
    class ESimsCam *GetCam();                                // 0x34A448
    void SetCameraDirector(class CameraDirector *director);  // 0x34A450
    // PS2 inlines GetWin in it.
    class E3DWindow *GetWinInline();
    void TransformToWorld(const struct EVec2 &screen, struct EVec3 &world); // 0x34A460
    void BeginSaveGame() const;                              // 0x32B698
    void EndSaveGame() const;                                // 0x34B118
    void SetBackgroundColor(float r, float g, float b) const; // 0x34B218
    void UseOptionsScreenAdjustXY() const;                   // 0x34B2F0
    // Wii's name; PS2's always answers no.
    int IsPlayerInSocialMode(int player) const;              // 0x34ABB8
    bool IsSaveGameEnabled() const;                          // 0x34B3A8
    const Level::LightingSequence *GetCurrentHouseLightingSequence() const; // 0x32A7E0
    const Level::LevelData *GetCurrentLevelData() const;     // 0x34A748
    bool SelectPrevInFamily(class Family *family, int index); // 0x32B128
    void ReverseSelectedPerson(); // 0x32B270  Wii's name
    // Wii: a function; inlined twice on PS2 (FindNextSelectablePerson). The next lead Sim after
    // index in family that is not person and can be selected; with anywhere, a Sim out of the
    // world counts too.
    inline class cXPerson *FindNextInFamily(class Family *family, int index, class cXPerson *person,
                                            bool anywhere);
    // Wii: a function; inlined on PS2 (ReverseSelectedPerson). Where person is in family, or -1.
    inline int GetFamilyIndexOfPerson(class ObjectModule *module, class Family *family,
                                      const class cXPerson *person) const;
};
extern EGlobal _globals;
// Wii: _emptyString, what the string lookups return when there is no row.
extern ELocString _emptyString; // 0x5294A8
// Wii: _dt, the length of the last frame in seconds; timers count down by it.
extern float _dt;      // 0x49FDC4
extern int gbUpdateUI; // 0x492128
extern int gbDrawUI;   // 0x492124
inline void EGlobal::SetUIUpdateEnable(int enable) const { gbUpdateUI = enable; }
inline int EGlobal::IsUIDrawEnabled() const { return gbDrawUI; }
inline void EGlobal::SetUIDrawEnable(int enable) const { gbDrawUI = enable; }

// Wii: ewcsncpy__FPUsPCUsUl, strncpy for 16-bit characters. The Wii's unsigned long is 32 bits, and so
// is the count here: AptParagraph::Build passes a u32 without widening it.
u16 *ewcsncpy(u16 *to, const u16 *from, u32 count);
// Wii: GetHouseNameText, the string name of house number index (1-based, clamped).
const char *GetHouseNameText(int index); // 0x347640

// ewcscpy, ewcslen and ewcscat are in base/core/ewcs.h.

// Wii: game/unity's helpers the UI targets call for the simulator's numbers. With no
// simulator, the getter gives 0 and the setter does nothing and returns false.
int GetSimulatorFunds();           // 0x34B3F8
bool SetSimulatorFunds(int funds); // 0x34B430, bool is a guess (1 or 0)
int GetSimPetPoints();             // 0x34B468, always 0 on PS2
// Wii: LoadHousePreloadDataset__FiPc. Starts loading the dataset "lot_<lot><suffix>".
u32 LoadHousePreloadDataset(int lot, char *suffix); // 0x34B488, the dataset's id

#endif
