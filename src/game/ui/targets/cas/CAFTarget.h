#ifndef GAME_UI_TARGETS_CAS_CAFTARGET_H
#define GAME_UI_TARGETS_CAS_CAFTARGET_H

#pragma interface

#include "common/BitFlags.h"
#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/UIDialog.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"
#include "engine/graphics/ELights.h"

// Wii: CAFTarget, the Create-a-Family screen's UI target ("caf" in its Flash calls). PS2
// vtable 0x4C7F90, which the destructor (0x281D18) stores at +0x84; its CasListener vtable
// 0x4C7F28 goes to +0x8C. Six slots, the UIObjectBase ones. Wii keeps the CasListener at
// 0xA4, so its fields from there are PS2's plus 0x1C. Names ours.
class CAFTarget : public UIObjectBase, public CasListener {
public:
    // Wii: CAFTarget::eCAFMode; only the values used are known.
    enum eCAFMode { CAF_MODE_FIDGET = 2, CAF_MODE_DIALOG = 3, CAF_MODE_GAME = 4 };
    // Wii: CAFTarget::eCharacterTargetMode and eCAFTargetState, SetTargetState's arguments;
    // the values are not known yet.
    enum eCharacterTargetMode { CHARACTER_TARGET_MODE_0 = 0 };
    enum eCAFTargetState { CAF_TARGET_STATE_0 = 0 };
    // Wii: CAFTarget::eCAFDialogNavOptions, SpawnYesNoDialog's first argument and the dialog
    // mode DialogNoSelectionCallback reads: 2 deletes a Sim, 3 chooses the first Sim.
    enum eCAFDialogNavOptions { CAF_DIALOG_DELETE_SIM = 2, CAF_DIALOG_INITIAL_SIM = 3 };

    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    CasMediator mCasMediator;    // 0x90  its own, with every slot's Sim listening to it. Name ours.
    CasSimState **mSimStates;    // 0xc4  Wii 0xE0, one per family slot
    CasSimRenderer **mRenderers; // 0xc8  Wii 0xE4, one per family slot
    int mSelectedSlot;           // 0xcc  Wii 0xE8, set when the sim selector opens
    // Wii 0xEC and 0xF0: the focus event's last two numbers (HandleCAS), as in CASTargetTSC6.
    int field_0xd0;              // 0xd0
    int field_0xd4;              // 0xd4
    int field_0xd8[4];           // 0xd8  the constructor sets 0, 4, 0, 0 (Wii 0xF4)
    // Wii 0x104, a stack of these; the destructor frees 16-byte elements.
    struct CAFUIScreenState {
        int field_0x0[4];
    };
    eastl::vector<CAFUIScreenState, eastl::allocator> mPreviousStates; // 0xe8
    UIScreenID mUnloadingScreen; // 0xf8  the Flash screen IsShutdown waits for
    int field_0xfc;              // 0xfc  Shutdown clears it
    BitFlags<u32> mFlags; // 0x100  Wii 0x11C; bit 14 while the screen is shown, and one bit
                          // per family slot that holds a Sim (HasCharacterInSlot)
    eCAFMode mCAFMode;    // 0x104  Wii 0x120
    UIDialog mDialog;     // 0x108  DialogOKSelectionCallback hides it
    int mDialogMode;      // 0x19c  what the dialog asked: 1, 2 or 3. Name ours.
    StackString2<256> mFamilyName; // 0x1a0  Wii 0x1C8; empty means the first Sim's last name. Name ours.
    class CASTargetTSC6 *mCASTarget; // 0x3a8  Create-a-Sim, while it is open over this screen
    int field_0x3ac;      // 0x3ac
    CasScene *mScene;     // 0x3b0  Wii: GetScene; Create-a-Sim borrows it
    u32 mButtonFilter;    // 0x3b4
    class PlumbBobModel *mPlumbBob; // 0x3b8
    ELights mPlumbBobLights;        // 0x3bc
    Character::eSpecies mTargetSpecies; // 0x4b4  SetTargetState's arguments
    eCAFTargetState mTargetState;       // 0x4b8
    eCharacterTargetMode mTargetMode;   // 0x4bc
    int mTargetParam;                   // 0x4c0
    int mSelection;       // 0x4c4  Wii 0x4EC: what the selected button does, "CAF_Selection"'s
                          // label (1 and 4 add a Sim, 2 edit, 3 delete, 5 cancel, 7 and 8 done)

    CAFTarget(bool a);                                             // 0x281268
    virtual ~CAFTarget();                                          // 0x281D18
    virtual void SetVariable(const char *name, const char *value); // 0x2828B8
    virtual int GetVariable(const char *name);                     // 0x282D40
    virtual int GetLocalizable(const char *name);                  // 0x282F58
    virtual void Update();                                         // 0x2830B8
    virtual void Draw(ERC *rc);                                    // 0x292F98

    // Wii's names: CreateASimBaseState::Update calls these four where the Wii does.
    void PlayClosingSequence();       // 0x292D48
    int IsClosingSequenceComplete();  // 0x292D80
    void ResetToCAFMainMode();        // 0x292EC8
    void LoadInitialScreen();         // 0x292EE8
    CasScene *GetScene() { return mScene; }
    bool SaveCASDataToNeighborhood(); // 0x2844D0  0 when no slot holds a Sim
    void SaveCharToFamilySlot(int slot); // 0x284668  Wii's name, from SaveCASDataToNeighborhood
    void StartupMediator();           // 0x282318
    void Init(bool a);                // 0x282138  Wii's name; the argument is unused on PS2
    void AddFamilyMember(int slot);   // 0x292C20  Wii's name
    void ShutdownMediator();          // 0x2823F8
    bool IsShutdown();                // 0x2824D0
    void UpdateSimAnimationTracksForNewSlide(int slide); // 0x282610
    void SetupSimsForCAF();           // 0x282750
    void EnterCAS();                  // 0x284248
    void EnterCASForEdit();           // 0x2843E0
    void DeleteAllClothingItemsInInventoryForAllSims(); // 0x284CF0
    void Shutdown();                  // 0x292CB0
    void UpdateSimAnimations();       // 0x292DC8
    void UpdateRenderer();            // 0x292F08
    // The same body, inlined in HandleCAS.
    void UpdateRendererInline()
    {
        if (mScene) {
            for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
                if (mRenderers[i])
                    mRenderers[i]->Update(_dt);
            }
        }
    }
    void SaveNewCharacter(CasSimDescription &desc, int slot, bool a); // 0x282B38  Wii's name
    void UpdateSelectorMode();        // 0x2831B0
    void HandleCAS();                 // 0x283B38
    void DialogOKSelectionCallback(int selection); // 0x293680
    void DialogYesNoSelectionCallback(int selection); // 0x285098  0 is yes
    void DialogNoSelectionCallback(); // 0x285418
    int PickFreeSimPositionNum(CasSimRenderer *renderer); // 0x2936D0
    void FreezeSimAnimations();       // 0x292E50  CasSceneDefault::PlayClosingSequence calls it
    int CountFamilyMembers();         // 0x293038
    bool FamilyMembersMax();          // 0x2930C8
    int LastFilledFamilyMemberSlot(); // 0x293168
    bool FamilyHasOneSim();           // 0x2931E8
    void ResetCharacterRotations();   // 0x293288
    void LoadCAFUIScreen();           // 0x293318
    void UnLoadCAFUIScreen();         // 0x293360
    void GotoGame();                  // 0x2933B8
    void EnterSimSelectorMode();      // 0x293400
    void ExitSimSelectorMode();       // 0x293488
    void HideFlashUIScreen();         // 0x2934A8
    void RefreshFlashUIScreen();      // 0x293508
    void SetCAFMode(eCAFMode mode);   // 0x293560
    void SetFidgetModeForAllSims(bool fidget); // 0x293598
    void SetTargetState(Character::eSpecies species, eCharacterTargetMode mode,
                        eCAFTargetState state, int a); // 0x2936B8
    void SpawnOKDialog(const u16 *text, const u16 *title); // 0x285570
    void SpawnYesNoDialog(eCAFDialogNavOptions option, const u16 *text, const u16 *title,
                          int a); // 0x284E40  Wii's name, from UpdateSelectorMode
    // The selected button: add, edit or delete a Sim, or finish the family.
    void onButtonSelect(); // 0x283A08
    // Wii: SetHandleInput, inlined on PS2: flag 13.
    void SetHandleInput(bool handle) { mFlags.setFlag(13, handle); }
    // Wii: SetHasCharacterInSlot, inlined on PS2 (SaveNewCharacter).
    void SetHasCharacterInSlot(int slot, bool has)
    {
        mFlags.setFlag(slot % NghResFile::GetNumSimsPerFamily(), has);
    }
    // Draw's three parts, in the Wii's order of calls.
    void DrawRenderer(ERC *rc); // 0x2834D8
    void DeallocateMorphResources(int slot); // 0x285768  Wii's name, from DrawRenderer
    void DrawTarget(ERC *rc);   // 0x283708
    void DrawPlumbBob(ERC *rc); // 0x283858

    // Wii keeps these as functions; PS2 inlines them (EnterSimSelectorMode, FamilyMembersMax)
    // and keeps out-of-line copies of the two counts as well. The loops compare signed, as
    // the Wii's do.
    bool HasCharacterInSlot(int slot) const
    {
        return mFlags[slot % NghResFile::GetNumSimsPerFamily()];
    }
    // True when a family slot has no Sim in it. Name ours.
    bool HasFreeSlot()
    {
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (!HasCharacterInSlot(i))
                return true;
        }
        return false;
    }
    int CountFamilyMembersInline()
    {
        int count = 0;
        for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
            if (HasCharacterInSlot(i))
                count++;
        }
        return count;
    }
    int LastFilledFamilyMemberSlotInline()
    {
        for (int i = NghResFile::GetNumSimsPerFamily() - 1; i >= 0; i--) {
            if (HasCharacterInSlot(i))
                return i;
        }
        return 0;
    }
};

#endif
