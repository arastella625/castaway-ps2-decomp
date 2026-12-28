#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/s2c/ACTTarget.h"
#include "game/ui/targets/s2c/ITBTarget.h"
#include "game/ui/targets/s2c/MDITarget.h"
#include "game/ui/targets/s2c/MOTTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/ui/targets/tsc5/RSPTarget.h"
#include "game/ui/targets/tsc5/SWSTarget.h"
#include "game/ui/targets/tsc6/MODTarget.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/GameData.h"
#include "game/CameraDirector.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/tsc6/KFTTarget.h"
#include "game/ui/targets/tsc6/PLNTarget.h"

// The pause loop, the filter, then each owned UI object deleted through its vtable and its
// pointer cleared, in this order. Wii calls DelVisibilityRef where PS2 calls AddVisibilityRef.
// Parked: the logic is complete, but the pause loop is a short loop whose closing branch GCC
// leaves in reorder mode, which tools/asm_filter.py refuses (the cXObject::Simulate case in
// HANDOFF.md). With the loop written as an if, dr.ps1 aligns 181 of 199 words, and the 18 that
// differ are the loop and the registers it shifts (the game keeps the count's base in s1).
#ifdef NON_MATCHING
H2DTarget::~H2DTarget()
{
    while (s_PauseCount)
        ReleasePause(false);
    _globals.mAptViewer->PopAptButtonFilter(mFilter);
    delete field_0xb4;
    field_0xb4 = 0;
    delete mSimSwitcher;
    mSimSwitcher = 0;
    delete mModeless;
    mModeless = 0;
    delete mMood;
    mMood = 0;
    delete mAction;
    mAction = 0;
    delete mRelationships;
    mRelationships = 0;
    delete mMotives;
    mMotives = 0;
    delete mActionMenu;
    mActionMenu = 0;
    delete field_0xac;
    field_0xac = 0;
    delete mThoughtBalloon;
    mThoughtBalloon = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x39);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "H2DTarget::~H2DTarget");
}
#endif

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

// PS2 keeps only the first of the Wii's three variables (H2D_MaxHoverItems and
// H2D_IsWideScreen are Wii additions).
int H2DTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("H2D_exists", name))
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}

inline void IncPauseInline(bool sounds)
{
    if (H2DTarget::s_PauseCount == 0) {
        if (GetSimulator())
            GetSimulator()->Pause();
        if (sounds) {
            if (GetSoundPlayer())
                GetSoundPlayer()->PauseSounds();
        }
    }
    if (sounds) {
        if (GetSoundPlayer())
            GetSoundPlayer()->SetGameMode(6);
    }
    H2DTarget::s_PauseCount++;
}

void H2DTarget::IncPause(bool sounds)
{
    IncPauseInline(sounds);
}

void H2DTarget::ReleasePause(bool sounds)
{
    if (s_PauseCount)
        s_PauseCount--;
    if ((u32)s_PauseCount < 2 && sounds) {
        if (GetSoundPlayer() && GetSimulator()) {
            GetSoundPlayer()->SetGameMode(1);
            GetSoundPlayer()->ResumeSounds();
        }
    }
    if (s_PauseCount == 0 && GetSimulator() && GetSoundPlayer())
        GetSimulator()->Resume();
}

// One kind of plan goes straight to the crafting screen; more open a picker first, the plans one
// or, when they are all clothing, the clothing one. GameData +0xBC remembers which.
bool H2DTarget::AutolaunchCrafting(int station)
{
    bool launched = false;
    PLNTarget::m_object = station;
    PlanManager *manager = PlanManager::GetInstance();
    const Plan *plan = manager->GetPlan(0, 0, station);
    if (plan == 0) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        return false;
    }
    int clothing = 0;
    int type = 0;
    bool several = false;
    do {
        if (KFTTarget::IsClothingType(plan->mType))
            clothing = plan->mType;
        else if (type == 0)
            type = plan->mType;
        else if (plan->mType != type)
            several = true;
        plan = manager->GetPlan(0, plan, station);
    } while (plan);
    IncPauseInline(false);
    if (several || (clothing && type)) {
        _gd.field_0xbc = 1;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2C);
        launched = true;
    } else if (clothing) {
        _gd.field_0xbc = 2;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2D);
        launched = true;
    } else if (type) {
        _gd.field_0xbc = 3;
        launched = true;
        field_0xb4 = new KFTTarget(station, this);
    }
    return launched;
}

s16 H2DTarget::GetCraftingResult()
{
    return KFTTarget::m_planCrafted;
}

void H2DTarget::ToggleHutObjectTransparency()
{
    UIAUDIO::Instance()->PlaySound(0x427A1515);
    switch (_globals.mHutTransparency) {
    case 0:
        _globals.mHutTransparency = 1;
        break;
    case 1:
        _globals.mHutTransparency = 2;
        break;
    case 2:
        _globals.mHutTransparency = 0;
        break;
    }
}

// Forwarders to the action queue and the Sim switcher.
void H2DTarget::AddAction(const Interaction *action, const BString2 &name, u32 icon,
                          ERShader *shader, u32 insertGUID) const
{
    if (mAction)
        mAction->AddAction(action, name, icon, shader, insertGUID);
}

void H2DTarget::ActivateSimSwitcher()
{
    if (mSimSwitcher)
        mSimSwitcher->ActivateSimSwitcher();
}

void H2DTarget::DeactivateSimSwitcher()
{
    if (mSimSwitcher)
        mSimSwitcher->DeactivateSimSwitcher();
}

void H2DTarget::RemoveAction(const Interaction *action) const
{
    if (mAction)
        mAction->RemoveAction(action);
}

void H2DTarget::NotifyLotEndOccured()
{
}

void H2DTarget::NotifyLotStartOccured()
{
    if (mMotives)
        mMotives->UpdateMotiveBars(true);
}

// The panels answer whether they were up.
bool H2DTarget::CloseSidePanels() const
{
    bool closed = false;
    if (mMotives) {
        if (mMotives->HideMotives())
            closed = true;
    }
    if (mRelationships) {
        if (mRelationships->HideRelationshipSidePanel())
            closed = true;
    }
    return closed;
}

// A pet has no relationship panel, so an open one closes and the d-pad icons go back. Wii also
// switches the mood panel to its pet mode.
void H2DTarget::SelectedPersonChanged(cXPerson *person)
{
    CleanupModelessDialogs();
    if (mMotives)
        mMotives->SelectedPersonChanged(person);
    if (person->IsPet()) {
        bool closed = false;
        if (mSidePanel == 2) {
            mRelationships->HideRelationshipSidePanel();
            closed = true;
        }
        if (closed) {
            mMood->SetDpadIcons((MODTarget::eSidePanelIcon)0);
            mMood->SetTextButtonPressed(false);
            mSidePanel = 0;
        }
    }
    if (_gd.GetPlayerCamera())
        _gd.GetPlayerCamera()->CenterOnSelectedSim();
}

void H2DTarget::ACTCancelModeExited()
{
    if (mActionCancelMode) {
        mActionCancelMode = false;
        if (mActionCancelFilter) {
            _globals.mAptViewer->PopAptButtonFilter(mActionCancelFilter);
            mActionCancelFilter = 0;
            if (mMood)
                mMood->RestoreLastDPadVisualState();
        }
    }
}

void H2DTarget::SpawnIntroThoughtBalloon(UIDialog *dialog)
{
    if (!mThoughtBalloon)
        mThoughtBalloon = new ITBTarget;
    mThoughtBalloon->SpawnIntroThoughtBalloon(dialog);
}

void H2DTarget::SpawnModelessDialog(UIDialog *dialog)
{
    if (mModeless)
        mModeless->SpawnModelessDialog(dialog);
}

void H2DTarget::CleanupModelessDialogs()
{
    if (mModeless)
        mModeless->CleanupModelessDialogs();
}

int H2DTarget::CountModelessDialogs()
{
    if (mModeless)
        return mModeless->CountModelessDialogs();
    return 0;
}

void H2DTarget::AddActionSimSwitcher(const Interaction *action, const BString2 &name, u32 icon,
                                     ERShader *shader, u32 insertGUID) const
{
    if (mSimSwitcher)
        mSimSwitcher->AddAction(action, name, icon, shader, insertGUID);
}

cXPerson *H2DTarget::GetSimSwitcherPlayer()
{
    if (mSimSwitcher)
        return mSimSwitcher->GetSimSwitcherPlayer();
    return 0;
}

bool H2DTarget::IsActionMenuFlashReady()
{
    bool ready = false;
    if (mActionMenu) {
        ready = mActionMenu->IsActionMenuFlashReady();
        if (!ready && field_0xec > 3.0f)
            ready = true;
    }
    return ready;
}

int H2DTarget::EnableSpeedControls(bool enable)
{
    mSpeedControlsEnabled = enable;
    return 1;
}

void H2DTarget::RelationshipChangeOccured(int change)
{
    if (change < 0)
        UIAUDIO::Instance()->PlaySound(0xE522567B);
    else if (change > 0)
        UIAUDIO::Instance()->PlaySound(0x31139249);
    if (mRelationships && mRelationships->IsRelationshipSidePanelActive())
        mRelationships->RelationshipChangeOccured();
    if (mMood)
        mMood->RelationshipChangeOccured();
}

// Not matched: 3 of 60 words, the end: the game tests LoadInProgress's answer with a branch over
// `move v0,zero`, ours with sltiu. Tried: `return !...`, if/else, a conditional, one ||-chain,
// one &&-chain and separate tests.
// HUDTarget::ShouldHUDBeVisible's test with the HUD's own flags left out, and not during a load.
#ifdef NON_MATCHING
bool H2DTarget::ShouldH2DBeVisible() const
{
    if (_gd.mHudTarget == 0)
        return false;
    if (GetSimulator() && _gd.mDrawGameStates && _gd.mInLevel) {
        CameraDirector *director = _globals.mCameraDirector;
        if (director) {
            if (director->IsInControl() && director->GetLetterBox())
                return false;
            if (director->IsForceDisableHud())
                return false;
        }
        if (_globals.field_0x484 || _globals.field_0x480 || _gd.mHudTarget->GetHudTransitionTarget())
            return false;
        if (LoadingScreenStateMachine::LoadInProgressOutOfLine())
            return false;
        else
            return true;
    }
    return false;
}
#endif

void H2DTarget::TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                        char *title, char *body, bool a, bool b, void (*callback)(int))
{
    mTutorial.TryCreateTutorialDialog(index, title, body, a, b, callback);
}

// Hides the icon of the speed shown so far and shows the new one's; normal speed has none.
// Nothing happens while a dialog is on its way up.
void H2DTarget::ShowSpeedIcon(int speed)
{
    if (speed == mSpeedIcon) {
        mSpeedIconDelay = 6;
        return;
    }
    if (_globals.mG2D->mSpawned && !_globals.mG2D->mActive)
        return;
    mReflow.OpenReflowBlock();
    switch (mSpeedIcon) {
    case 0:
        break;
    case 1:
        mReflow.Reflow_Id("H2D_fastforward_swf");
        mReflow.Reflow_Visibility(false);
        break;
    case 2:
        mReflow.Reflow_Id("H2D_veryfastforward_swf");
        mReflow.Reflow_Visibility(false);
        break;
    case 3:
        mReflow.Reflow_Id("H2D_pause_swf");
        mReflow.Reflow_Visibility(false);
        break;
    }
    mSpeedIcon = speed;
    switch (speed) {
    case 0:
        break;
    case 1:
        mReflow.Reflow_Id("H2D_fastforward_swf");
        mReflow.Reflow_Visibility(true);
        mSpeedIconDelay = 6;
        break;
    case 2:
        mReflow.Reflow_Id("H2D_veryfastforward_swf");
        mReflow.Reflow_Visibility(true);
        mSpeedIconDelay = 6;
        break;
    case 3:
        mReflow.Reflow_Id("H2D_pause_swf");
        mReflow.Reflow_Visibility(true);
        mSpeedIconDelay = 6;
        break;
    }
    mReflow.SubmitReflowBlock();
}

void H2DTarget::RemoveAllActions() const
{
    if (mAction)
        mAction->RemoveAllActions();
}
