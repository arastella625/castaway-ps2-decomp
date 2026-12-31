#include "game/ui/targets/cas/CAFTarget.h"
#include "common/EGlobal.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasScene.h"
#include "game/cas/SimModelTSC6.h"

inline CasEventInitCharacter::~CasEventInitCharacter()
{
}

// The event keeps its own copy of the Sim (as in CASTargetTSC6Buttons.cpp).
inline CasEventInitCharacter::CasEventInitCharacter(CasSimDescription &description, bool render, int id, bool block)
    : mSimDescription(0), mRenderCharacter(render), mId(id), mBlockOnLoad(block)
{
    SetCategory(CATEGORY_INIT_CHARACTER);
    mSimDescription = new CasSimDescription(description);
}

int CAFTarget::CountFamilyMembers()
{
    return CountFamilyMembersInline();
}

bool CAFTarget::FamilyMembersMax()
{
    return CountFamilyMembersInline() == NghResFile::GetNumSimsPerFamily();
}

int CAFTarget::LastFilledFamilyMemberSlot()
{
    return LastFilledFamilyMemberSlotInline();
}

// True once any slot's Sim has a description; the loop stops there.
bool CAFTarget::FamilyHasOneSim()
{
    bool found = false;
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily() && !found; i++) {
        if (mSimStates[i] && mSimStates[i]->GetSimDescription())
            found = true;
    }
    return found;
}

void CAFTarget::ResetCharacterRotations()
{
    for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
        if (HasCharacterInSlot(i))
            mRenderers[i]->SetCharacterRotation(0.0f);
    }
}

// Screen 0x1C is the family screen's Flash movie.
void CAFTarget::LoadCAFUIScreen()
{
    UIScreenManager *manager = _globals.mScreenManager;
    if (!manager->IsScreenManaged((UIScreenID)0x1c))
        manager->LoadUIScreen((UIScreenID)0x1c);
}

void CAFTarget::UnLoadCAFUIScreen()
{
    UIScreenManager *manager = _globals.mScreenManager;
    if (manager->IsScreenManaged((UIScreenID)0x1c)
        && !manager->IsUIScreenMarkedForUnloading((UIScreenID)0x1c))
        manager->UnloadUIScreen((UIScreenID)0x1c);
}

// Saves the family and asks the flow for state 0x21, the game.
void CAFTarget::GotoGame()
{
    SaveCASDataToNeighborhood();
    _globals.mTransitionType = 1;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x21);
    SetCAFMode(CAF_MODE_GAME);
}

void CAFTarget::EnterSimSelectorMode()
{
    mSelectedSlot = LastFilledFamilyMemberSlotInline();
    HideFlashUIScreen();
}

void CAFTarget::ExitSimSelectorMode()
{
    RefreshFlashUIScreen();
}


void CAFTarget::HideFlashUIScreen()
{
    if (mFlags[14]) {
        mFlags.setFlag(14, false);
        AptViewer_CallFunction("cafHide", 0, 0, 0, 0);
    }
}

void CAFTarget::RefreshFlashUIScreen()
{
    if (!mFlags[14])
        mFlags.setFlag(14, true);
    AptViewer_CallFunction("cafRefresh", 0, 0, 0, 0);
}

// The Sims fidget only in mode 2.
void CAFTarget::SetCAFMode(eCAFMode mode)
{
    mCAFMode = mode;
    if (mode == CAF_MODE_FIDGET)
        SetFidgetModeForAllSims(true);
    else
        SetFidgetModeForAllSims(false);
}

void CAFTarget::SetFidgetModeForAllSims(bool fidget)
{
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        CasSimRenderer *renderer = mRenderers[i];
        if (renderer)
            renderer->SetUseFidgetAnimations(fidget);
    }
}

// The Sims in every mode but 2, which draws the target instead; mode 1 adds the plumb bob.
void CAFTarget::Draw(ERC *rc)
{
    switch (mCAFMode) {
    case 0:
    case 3:
    case 4:
        DrawRenderer(rc);
        break;
    case 1:
        DrawRenderer(rc);
        DrawPlumbBob(rc);
        break;
    case 2:
        DrawTarget(rc);
        break;
    }
}

// String arrays, not literals: strcpy from a literal is expanded inline, and the game calls it.
static const char sAdd[] = "Add";
static const char sEdit[] = "Edit";
static const char sDelete[] = "Delete";
static const char sSim[] = "Sim";
static const char sDone[] = "Done";
static const char sCancel[] = "Cancel";
static const char sLoaded[] = "loaded";
static const char sHasSim[] = "hasSim";
static const char sMax[] = "max";

// Ignored while input is off. Cases 2 and 3 pick a Sim (when there is one); 4 adds a Sim; 5
// and 7 finish the family, which needs at least one Sim.
void CAFTarget::onButtonSelect()
{
    if (!mFlags[13])
        return;
    switch (mSelection) {
    case 0:
    case 8:
    default:
        break;
    case 2:
    case 3:
        if (CountFamilyMembers() > 0) {
            SetHandleInput(false);
            EnterSimSelectorMode();
        }
        break;
    case 4:
        SetTargetState((Character::eSpecies)1, CHARACTER_TARGET_MODE_0, CAF_TARGET_STATE_0, 0);
        SetCAFMode(CAF_MODE_FIDGET);
        break;
    case 5:
    case 7:
        if (FamilyHasOneSim()) {
            if (CountFamilyMembers() > 1) {
                mSelection = 8;
                SetHandleInput(false);
                EnterSimSelectorMode();
            } else {
                GotoGame();
            }
        } else {
            SpawnOKDialog(_globals.GetNewUIString("cap_msg_minimum_sims", 0), (const u16 *)"");
        }
        break;
    }
}

// "CAF_exists" also marks the screen as loaded and shown (flags 12 and 14); input is allowed
// once flags 12 and 13 are both set.
// A new Sim for the slot: its state and renderer join this screen's mediator, the slot is marked
// filled (and, in the save, as new when `isNew`), and the Sim is built from a copy of `desc`.
void CAFTarget::SaveNewCharacter(CasSimDescription &desc, int slot, bool isNew)
{
    CasMediator *mediator = &mCasMediator;
    mSimStates[slot] = new CasSimState(desc, slot);
    mSimStates[slot]->SetMediator(mediator);
    mediator->SetSimState(mSimStates[slot]);
    mediator->AddListener(mSimStates[slot]);
    mRenderers[slot] = new CasSimRenderer(slot, true);
    mRenderers[slot]->SetPositionNum(PickFreeSimPositionNum(mRenderers[slot]));
    mRenderers[slot]->SetMediator(mediator);
    mediator->SetSimRenderer(mRenderers[slot]);
    mediator->AddListener(mRenderers[slot]);
    SetHasCharacterInSlot(slot, true);
    _gd.mCustomChars[slot].mNewSimInSlot = isNew;
    mediator->PostEvent(CasEventInitCharacter(*mSimStates[slot]->GetSimDescription(), true, slot, false));
}

int CAFTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("CAF_exists", name) == 0) {
        strcpy(result, sLoaded);
        mFlags.setFlag(12, true);
        mFlags.setFlag(14, true);
    } else if (strcmp("CAF_AllowInput", name) == 0) {
        strcpy(result, mFlags[12] && mFlags[13] ? "1" : "0");
    } else if (strcmp("CAF_FamState", name) == 0) {
        if (FamilyHasOneSim() && !FamilyMembersMax())
            strcpy(result, sHasSim);
        else if (FamilyMembersMax())
            strcpy(result, sMax);
    } else if (strcmp("CAF_ToHighlight", name) == 0) {
        switch (mSelection) {
        case 0:
        default:
            break;
        case 1:
            strcpy(result, sAdd);
            break;
        case 2:
            strcpy(result, sEdit);
            break;
        case 3:
            strcpy(result, sDelete);
            break;
        case 4:
            strcpy(result, sSim);
            break;
        case 5:
            strcpy(result, sCancel);
            break;
        case 7:
        case 8:
            strcpy(result, sDone);
            break;
        }
    }
    strlen(result);
    return (int)result;
}

int CAFTarget::GetLocalizable(const char *name)
{
    // Never read: only the store at +8 is left (sb at sp+8), the terminator SVQTarget writes
    // after copying an eight-character key. The Wii has neither.
    char key[0x100];
    key[8] = 0;
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("CAF_Selection", name) == 0) {
        switch (mSelection) {
        case 0:
        default:
            break;
        case 1:
        case 4:
            ewcscpy(text, _globals.GetNewUIString("cas_family_add_sim", 0));
            break;
        case 2:
            ewcscpy(text, _globals.GetNewUIString("cas_family_edit", 0));
            break;
        case 3:
            ewcscpy(text, _globals.GetNewUIString("cas_family_delete", 0));
            break;
        case 5:
            ewcscpy(text, _globals.GetNewUIString("cancel", 0));
            break;
        case 7:
        case 8:
            ewcscpy(text, _globals.GetNewUIString("done", 0));
            break;
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

void CAFTarget::FreezeSimAnimations()
{
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        if (mRenderers[i])
            mRenderers[i]->FreezeSimAnimations();
    }
}

void CAFTarget::SetTargetState(Character::eSpecies species, eCharacterTargetMode mode,
                               eCAFTargetState state, int a)
{
    mTargetSpecies = species;
    mTargetState = state;
    mTargetMode = mode;
    mTargetParam = a;
}

// Flash's commands to the Create-a-Family screen. The Wii's SetVariable also takes the Wii
// remote's grid keys after "CAF_ShowCallout"; PS2 has none of those. The second test of
// "CAF_RefreshCallout" can never be reached, and "CAF_ShowCallout" does nothing; both are the
// Wii's too.
void CAFTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("CAF_RefreshCallout", name) == 0) {
        if (mCAFMode != CAF_MODE_FIDGET) {
            SetCAFMode((eCAFMode)0);
            SetupSimsForCAF();
        }
        if (mCAFMode == 0)
            mFlags.setFlag(14, true);
    } else if (strcmp("CAF_SelectorModeLoaded", name) == 0) {
        SetHandleInput(true);
    } else if (mCAFMode == 0) {
        if (strcmp("CAF_Cancel", name) == 0) {
            SpawnYesNoDialog((eCAFDialogNavOptions)1, _globals.GetNewUIString("car_exit_prompt", 0),
                             (const u16 *)"", 1);
        } else if (strcmp("CAF_Highlight", name) == 0) {
            if (strcmp("Add", value) == 0) {
                mSelection = 1;
            } else if (strcmp("Edit", value) == 0) {
                mSelection = 2;
            } else if (strcmp("Delete", value) == 0) {
                mSelection = 3;
            } else if (strcmp("Sim", value) == 0) {
                mSelection = 4;
            } else if (strcmp("Done", value) == 0) {
                mSelection = 7;
                DeleteAllClothingItemsInInventoryForAllSims();
            } else if (strcmp("Cancel", value) == 0) {
                mSelection = 5;
            } else {
                mSelection = 0;
            }
        } else if (strcmp("CAF_Accept", name) == 0) {
            onButtonSelect();
        } else if (strcmp("CAF_HideCallout", name) == 0) {
            if (mSelection != 6)
                SetCAFMode((eCAFMode)1);
        } else if (strcmp("CAF_RefreshCallout", name) == 0) {
        } else if (strcmp("CAF_ShowCallout", name) == 0) {
        }
    }
}

// One slot's Sim, or every one with a negative index.
void CAFTarget::DeallocateMorphResources(int index)
{
    if (index >= 0) {
        if (index < (int)NghResFile::GetNumSimsPerFamily()) {
            if (mRenderers[index] && mRenderers[index]->GetSimModel())
                mRenderers[index]->GetSimModel()->DeallocateMorphResources();
        }
    } else {
        for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
            if (mRenderers[i] && mRenderers[i]->GetSimModel())
                mRenderers[i]->GetSimModel()->DeallocateMorphResources();
        }
    }
}

void CAFTarget::PlayClosingSequence()
{
    if (mScene)
        mScene->PlayClosingSequence();
}

int CAFTarget::IsClosingSequenceComplete()
{
    return mScene ? mScene->IsClosingSequenceComplete() : 1;
}

void CAFTarget::ResetToCAFMainMode()
{
    SetCAFMode((eCAFMode)0);
}

void CAFTarget::LoadInitialScreen()
{
    LoadCAFUIScreen();
}
