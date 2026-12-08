#include "game/ui/targets/cas/CAFTarget.h"
#include "common/EGlobal.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIScreenManager.h"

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
