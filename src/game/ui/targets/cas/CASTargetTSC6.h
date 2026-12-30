#ifndef GAME_UI_TARGETS_CAS_CASTARGETTSC6_H
#define GAME_UI_TARGETS_CAS_CASTARGETTSC6_H

#pragma interface

#include "common/BitFlags.h"
#include "common/eastl.h"
#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/UIDialog.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/ui/core/UIScreenManager.h"

class CASArchetypeTarget;
class CASGridTarget;
class CASPersonalTarget;
class CasNpcEditor;
class CasScene;
class CasSimRenderer;
class CasSimState;
class EResource;
class K2YTarget;
class StringBuffer2;

// Wii: CASTargetTSC6, the Create-a-Sim main UI target ("cmu" in its Flash calls). PS2 vtable
// 0x4C8038, which the destructor (0x285F10) stores at +0x84; its CasListener vtable
// 0x4C7FD0 goes to +0x8C and overrides only the destructor (the slots are CasListener's own).
// The slots after Draw are the Wii's order. The Wii keeps the CasListener at 0xA4 and the
// mediator pointer below at 0xD4; from 0x3FC Wii's fields are PS2's plus 0x28. Names ours.
class CASTargetTSC6 : public UIObjectBase, public CasListener {
public:
    // Wii: CASTargetTSC6::CASUIScreenState, what one Flash screen shows; the target keeps a
    // stack of them. 0x3C bytes on PS2, from the copy RefreshFlashUIScreen makes of its
    // argument. Names ours.
    struct CASUIScreenState {
        int field_0x0;         // 0x00  what BuildButtonString returns: how many buttons
        char mScreenName[0xc]; // 0x04  the first argument of cmuRefresh, the buttons' string
        u32 mScreen;           // 0x10  the second, as a number: the selected button
        int mButtons[9];       // 0x14  Wii: eCASMenuButtons, which BuildButtonString fills in
        int mScreenID;         // 0x38  an eScreenName
    };

    // Wii: CASTargetTSC6::eScreenName, which CAS screen; only the values used are known.
    enum eScreenName {
        SCREEN_MAIN = 1,
        SCREEN_BODY = 2,
        SCREEN_BODY_MORPH_BODY = 3,
        SCREEN_BODY_MORPH_HEAD = 4,
        SCREEN_PET_MAIN = 6,
        SCREEN_KEYBOARD = 14
    };
    // Wii: CASTargetTSC6::eCASMenuButtons, a button's place on its screen; -1 is back.
    enum eCASMenuButtons { BUTTON_BACK = -1, BUTTON_0 };

    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    UIScreenID mScreen;          // 0x90  the Flash screen that is loaded
    UIScreenID mUnloadingScreen; // 0x94  the one UnloadLastScreen let go of
    int field_0x98;              // 0x98
    int field_0x9c;              // 0x9c
    int field_0xa0;              // 0xa0  BroadcastNewFocus sends this and the next
    int field_0xa4;              // 0xa4
    eastl::vector<u32, eastl::allocator> field_0xa8; // 0xa8  four-byte elements
    CasMediator *field_0xb8; // 0xb8  Wii 0xD4: IsViewingMirror asks it for the mode
    CasSimState **mSimStates;    // 0xbc  one per family slot, as in CAFTarget
    CasSimRenderer **mRenderers; // 0xc0  one per family slot
    BitFlags<u32> mFlags;        // 0xc4  Wii 0xE0: 6 the mediator is running, 10 takes input
                                 //       (Wii: SetHandleInput), 12 Shutdown has run, 13 and 14
                                 //       the Create-a-Family screen is to go on, and how
    int mSlot;                   // 0xc8  the Sim being edited
    CasScene *mScene;            // 0xcc  Wii 0xE8
    u32 mButtonFilter;           // 0xd0  Wii 0xEC
    UIDialog mDialog;            // 0xd4  DialogOKSelectionCallback hides it
    int field_0x168;             // 0x168
    StackString2<256> mFamilyName; // 0x16c  Wii 0x194, as CAFTarget's. Name ours.
    int mShutdownStep;           // 0x374  Wii 0x39C
    CasNpcEditor *mNpcEditor;    // 0x378
    eastl::vector<CASUIScreenState, eastl::allocator> mPreviousStates; // 0x37c  Wii 0x3A4, a stack
    K2YTarget *mKeyboard;        // 0x38c  Wii 0x3B4
    CASPersonalTarget *mPersonalTarget; // 0x390
    CASArchetypeTarget *field_0x394; // 0x394  Wii 0x3BC: the archetype grid's target
    CASGridTarget *mGridTarget;  // 0x398  Wii 0x3C0
    f32 mLastMorphScale;         // 0x39c  our name: the last slider value posted (Wii 0x3C4)
    // The arrows beside a button step through its choices. Names ours.
    int mArrowStep;              // 0x3a0  Wii 0x3C8: 1 or -1, 0 once the new choice is shown
    int mCurrentChoice[7];       // 0x3a4  Wii 0x3CC: each button's choice, from 1 as shown
    s16 mDyeCounts[10];          // 0x3c0  the dyes held when the design screen opened, by colour;
                                 //        the last is the item under the cursor
    CASUIScreenState mCurrentState; // 0x3d4  Wii 0x3FC
    int field_0x410;                // 0x410
    int mLastMorphRegion;           // 0x414  our name: the region it was posted for (Wii 0x440)
                                    // 0x418 is the size EnterCAS allocates

    CASTargetTSC6(bool a);                                         // 0x285850
    virtual ~CASTargetTSC6();                                      // 0x285F10
    virtual void SetVariable(const char *name, const char *value); // 0x286990
    virtual int GetVariable(const char *name);                     // 0x288628
    virtual int GetLocalizable(const char *name);                  // 0x288B20
    virtual void Update();                                         // 0x28BEA0
    virtual void Draw(ERC *rc);                                    // 0x294770
    virtual void Init(bool a);                                     // 0x286328
    virtual bool IsShutdown();                                     // 0x2866A0
    virtual CASTargetTSC6 *GetCASTarget();                         // 0x2928A8
    virtual void GotoInitialScreen();                              // 0x294850
    virtual int GetCurrentUIFocus() const;                         // 0x2928B0
    virtual bool IsViewingMirror() const;                          // 0x294878
    virtual void HideFlashUIScreen();                              // 0x293E70
    virtual void RefreshCurrentScreen();                           // 0x293EA0
    virtual void AddBonusClothingItem(int item);                   // 0x28D7C0
    virtual void StartupMediator(bool a);                          // 0x28C398
    virtual void ShutdownMediator();                               // 0x28C4B0
    virtual void ChangeMediator(int mode, CasSimState *state);     // 0x28C5D8
    virtual void BroadcastNewFocus();                              // 0x2949A0
    virtual int ConvertUIFocusToEventFocus(int focus) const;       // 0x292978

    void RefreshFlashUIScreen(CASUIScreenState state);    // 0x293F20
    inline void RefreshFlashUIScreenInline(CASUIScreenState state);
    int GetCurrentUIFocus(CASUIScreenState state) const;  // 0x28BFE8
    void OverlayNewFlashScreen(eScreenName screen, u32 a); // 0x28B1B0
    void EnterCASEditMode(CasSimState *state);             // 0x294890
    void OverlayArchetypeScreen();                         // 0x2944B8
    // Copies the keyboard's two name strings into the edited Sim's description; the last
    // name also becomes the family name.
    void SaveName();                                       // 0x2946C0

    int BuildButtonString(eScreenName screen, char *text, eCASMenuButtons *buttons); // 0x28B438
    int FashionDesignBuildButtonStr(char *text, eCASMenuButtons *buttons);           // 0x28B6A8
    void InitializeToScreen(CASUIScreenState &state, eScreenName screen);            // 0x294240
    void OverlayNewFlashScreenHidePrevious(eScreenName screen, u32 selected);        // 0x294280
    void RestorePreviousFlashScreen(bool refresh);         // 0x294018
    void OverlayGridScreenHideCurrentScreen();             // 0x2943F8
    void OverlayPersonalScreen(bool a);                    // 0x294458
    // Writes "choice/choices" for one of the design screen's buttons.
    void PrintCurrentAndMaxOptionString(char *text, int focus, int option); // 0x28BA30
    inline Character::eBodyPart ConvertPartUIFocusToBodyPartInline(int focus);
    int ConvertIndexToMorphRegion(eScreenName screen, u32 index); // 0x294508
    Character::eBodyPart ConvertPartUIFocusToBodyPart(int focus); // 0x2945C8
    void LaunchKeyboard();                                 // 0x28BD48
    void RemoveKeyboard();                                 // 0x294658
    CasScene *CreateScene(const int mode);                 // 0x294910
    void GobackAndRestore();                               // 0x294AC0
    bool UnloadLastScreen();                               // 0x294B00
    void GotoGame();                                       // 0x294B98
    void Shutdown();                                       // 0x294BD8
    void DialogOKSelectionCallback(int selection);         // 0x294CE8
    void DialogNoSelectionCallback();                      // 0x294CE0
    void SpawnOKDialog(const u16 *text, const u16 *title); // 0x28D5C8
    void SetVariable_CGR_Hit(const char *value);           // 0x286BD0
    void SetVariable_CAS_nav(const char *value);           // 0x287748
    void HandleArrowButton(const char *value);             // 0x288328
    inline bool StorePersonality();
    void SetVariable_CMU_sexSet(const char *value);        // 0x287438
    void SetVariable_CMU_morphVal(const char *name, const char *value); // 0x287228
    void SetVariable_CGR_Delete(const char *value);        // 0x286FF0
    bool SaveCASDataToNeighborhood();                      // 0x28DB48  0 when no slot holds a Sim
    void SaveSimToFamilySlot(int slot);                    // 0x28DD18  Wii's name
    void ChangeToSelectedArchetype();                      // 0x28D148
    void BackoutAndShutdown(bool a);                       // 0x28CA80
    void SpawnYesNoDialog(int options, const u16 *text, const u16 *title, int a,
                          CBFunctor1<int> *callback);      // 0x28CB48
    void InstallCMUFlashCommands();                        // 0x28AB98
    static void PreloadIdleAnimations();                   // 0x286798
    static void UnloadIdleAnimations();                    // 0x2868C0
    static void PreloadGridIconShaders();                  // 0x293A68
    static void UnloadGridIconShaders();                   // 0x293AE0

    enum { GRID_SHADER_COUNT = 17 };
    static const u32 kGRID_SHADERS_IDS[GRID_SHADER_COUNT];     // 0x4C5EC8
    static EResource *s_pGridIconShaders[GRID_SHADER_COUNT];   // 0x499708
    // The idle animations, the women's first, and the character kept with them. Names ours.
    static EResource **s_pIdleAnimations;                      // 0x49974C
    static EResource *s_pIdleCharacter;                        // 0x499750

    void SetVariable_CMU_Randomize(const char *value);     // 0x287600
    void SetVariable_CHT_Accept(const char *value);        // 0x293B40
    f32 GetVariable_CMU_iniMorph(const char *name);        // 0x2889B0
    void GetLocalizable_GenderScreen(const char *name, u16 *text); // 0x288CD8
    void GetLocalizable_MainScreen(const char *name, u16 *text); // 0x288E58
    void GetLocalizable_BodyScreen(const char *name, u16 *text); // 0x289130
    void GetLocalizable_BodyMorphBodyScreen(const char *name, u16 *text); // 0x2894E0
    void GetLocalizable_BodyMorphHeadScreen(const char *name, u16 *text); // 0x289708
    void GetLocalizable_FashionScreen(const char *name, u16 *text); // 0x289A20
    void GetLocalizable_FashionHeadScreen(const char *name, u16 *text); // 0x289D08
    void GetLocalizable_FashionTopScreen(const char *name, u16 *text); // 0x28A348
    void GetLocalizable_FashionBottomScreen(const char *name, u16 *text); // 0x28A4B0
    void GetLocalizable_FashionAccessoriesScreen(const char *name, u16 *text); // 0x28A6E8
    void GetLocalizable_FashionDesignScreen(const char *name, u16 *text); // 0x28A920
    bool ConvertPartUIFocusOptionToChangeEvent(int focus, int button, int &change); // 0x28B8C0
    void OnButtonSelect(const char *value);                // 0x287978
    void OnButtonChange(const char *value);                // 0x2881D8
    void OnButtonSelect_GenderScreen(eCASMenuButtons button);             // 0x293BC0
    void OnButtonSelect_MainScreen(eCASMenuButtons button);               // 0x287AA8
    void OnButtonSelect_BodyScreen(eCASMenuButtons button);               // 0x293C68
    void OnButtonSelect_BodyMorphBodyScreen(eCASMenuButtons button);      // 0x293CE8
    void OnButtonSelect_BodyMorphHeadScreen(eCASMenuButtons button);      // 0x287BD8
    void OnButtonSelect_FashionScreen(eCASMenuButtons button);            // 0x287D50
    void OnButtonSelect_FashionHeadScreen(eCASMenuButtons button);        // 0x287EE8
    void OnButtonSelect_FashionTopScreen(eCASMenuButtons button);         // 0x293DC0
    void OnButtonSelect_FashionBottomScreen(eCASMenuButtons button);      // 0x293DF0
    void OnButtonSelect_FashionAccessoriesScreen(eCASMenuButtons button); // 0x293E30
    void OnButtonSelect_FashionDesignScreen(eCASMenuButtons button);      // 0x287FE8

    // Wii: a function, inlined on PS2.
    bool IsTargetReady() const { return mFlags[15]; } // Wii: isTargetReady
    // Wii: HasCharacterInSlot; six slots here where CAFTarget asks NghResFile.
    bool HasCharacterInSlot(int slot) const { return mFlags[slot % 6]; }
    void SetHasCharacterInSlot(int slot, bool has) { mFlags.setFlag(slot % 6, has); } // Wii's name
    StringBuffer2 &GetFamilyName() { return mFamilyName; }
    // Wii: isTargetDone, IsShuttingdown and ShouldSaveCharacter (CAFTarget::HandleCAS).
    bool IsTargetDone() const { return mFlags[13]; }
    bool IsShuttingDown() const { return mFlags[12]; }
    bool ShouldSaveCharacter() const { return mFlags[14]; }
    void SetHandleInput(bool handle) { mFlags.setFlag(10, handle); }
};

#endif
