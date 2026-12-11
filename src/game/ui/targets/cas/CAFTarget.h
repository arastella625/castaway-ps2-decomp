#ifndef GAME_UI_TARGETS_CAS_CAFTARGET_H
#define GAME_UI_TARGETS_CAS_CAFTARGET_H

#pragma interface

#include "common/BitFlags.h"
#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/NghResFile.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/cas/CasSimRenderer.h"
#include "game/ui/targets/cas/CasSimState.h"

// Wii: CAFTarget, the Create-a-Family screen's UI target ("caf" in its Flash calls). PS2
// vtable 0x4C7F90, which the destructor (0x281D18) stores at +0x84; its CasListener vtable
// 0x4C7F28 goes to +0x8C. Six slots, the UIObjectBase ones. Wii keeps the CasListener at
// 0xA4, so its fields from there are PS2's plus 0x1C. Names ours.
class CAFTarget : public UIObjectBase, public CasListener {
public:
    // Wii: CAFTarget::eCAFMode; only the values used are known.
    enum eCAFMode { CAF_MODE_FIDGET = 2, CAF_MODE_GAME = 4 };
    // Wii: CAFTarget::eCharacterTargetMode and eCAFTargetState, SetTargetState's arguments;
    // the values are not known yet.
    enum eCharacterTargetMode { CHARACTER_TARGET_MODE_0 = 0 };
    enum eCAFTargetState { CAF_TARGET_STATE_0 = 0 };

    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    u8 pad_0x90[0x34];
    CasSimState **mSimStates;    // 0xc4  Wii 0xE0, one per family slot
    CasSimRenderer **mRenderers; // 0xc8  Wii 0xE4, one per family slot
    int mSelectedSlot;           // 0xcc  Wii 0xE8, set when the sim selector opens
    u8 pad_0xd0[0x30];
    BitFlags<u32> mFlags; // 0x100  Wii 0x11C; bit 14 while the screen is shown, and one bit
                          // per family slot that holds a Sim (HasCharacterInSlot)
    eCAFMode mCAFMode;    // 0x104  Wii 0x120
    u8 pad_0x108[0x3ac];
    Character::eSpecies mTargetSpecies; // 0x4b4  SetTargetState's arguments
    eCAFTargetState mTargetState;       // 0x4b8
    eCharacterTargetMode mTargetMode;   // 0x4bc
    int mTargetParam;                   // 0x4c0
    int mSelection;       // 0x4c4  Wii 0x4EC: what the selected button does, "CAF_Selection"'s
                          // label (1 and 4 add a Sim, 2 edit, 3 delete, 5 cancel, 7 and 8 done)

    virtual ~CAFTarget();                                          // 0x281D18
    virtual void SetVariable(const char *name, const char *value); // 0x2828B8
    virtual int GetVariable(const char *name);                     // 0x282D40
    virtual int GetLocalizable(const char *name);                  // 0x282F58
    virtual void Update();                                         // 0x2830B8
    virtual void Draw(ERC *rc);                                    // 0x292F98

    void SaveCASDataToNeighborhood(); // 0x2844D0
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
    // The selected button: add, edit or delete a Sim, or finish the family.
    void onButtonSelect(); // 0x283A08
    // Wii: SetHandleInput, inlined on PS2: flag 13.
    void SetHandleInput(bool handle) { mFlags.setFlag(13, handle); }
    // Draw's three parts, in the Wii's order of calls.
    void DrawRenderer(ERC *rc); // 0x2834D8
    void DrawTarget(ERC *rc);   // 0x283708
    void DrawPlumbBob(ERC *rc); // 0x283858

    // Wii keeps these as functions; PS2 inlines them (EnterSimSelectorMode, FamilyMembersMax)
    // and keeps out-of-line copies of the two counts as well. The loops compare signed, as
    // the Wii's do.
    bool HasCharacterInSlot(int slot) const
    {
        return mFlags[slot % NghResFile::GetNumSimsPerFamily()];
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
