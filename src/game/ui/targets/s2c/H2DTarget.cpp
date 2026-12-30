#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/ui/targets/s2c/RMDTarget.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/EHouse.h"
#include "engine/utility/EController.h"
#include "engine/manager/EControllerManager.h"
#include "game/EPictureInPicture.h"
#include "game/ui/targets/s2c/H2DTargetInline.h"
#include "game/UIDB.h"
#include "engine/manager/EFontManager.h"
#include "game/AptParagraph.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERC.h"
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
void H2DTarget::DisplayFastForwardState(int speed)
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

// "Game over", centred, in the largest size from 50 down that fits.
void H2DTarget::Draw(ERC *rc)
{
    if (!mShowGameOver)
        return;
    BString2 text;
    text = _globals.GetNewUIString("gameover", 0);
    AptParagraph paragraph;
    EVec4 colour(0.99f, 0.99f, 0.51f, 1.0f);
    EVec2 origin(64.0f, 448.0f * 0.45f);
    EVec2 bounds(576.0f, 246.4f);
    f32 scale = 0.1f;
    f32 width = bounds.x - origin.x;
    width *= 1.0f - scale;
    f32 fontSize = 50.0f;
    paragraph.Build(origin, bounds, fontSize, colour, AptParagraph::kAlignment2,
                    (u16 *)text.c_str());
    while (paragraph.GetPrintWidth() > width && fontSize > 9.0f) {
        fontSize -= 0.2f;
        paragraph.Build(origin, bounds, fontSize, colour, AptParagraph::kAlignment2,
                    (u16 *)text.c_str());
    }
    EMat4 matrix;
    matrix.Id();
    matrix.PostScale(1.0f + scale, 1.0f, 1.0f);
    matrix.PostTranslate(-320.0f * scale, 0.0f, 0.0f);
    _globals.mFont->SetColor(colour);
    EVec4 multiply(1.0f);
    EVec4 add(0.0f);
    mFont->Select(rc);
    rc->ZTest(false, 2, 1, 0);
    paragraph.Draw(rc, &matrix, &multiply, &add);
}

H2DTarget::H2DTarget()
    : mMood(0), mActionMenu(0), field_0x94(0), mMotives(0), mRelationships(0), mAction(0),
      mThoughtBalloon(0), mModeless(0), field_0xac(0), mSimSwitcher(0), field_0xb4(0), field_0xb8(0),
      mRewardMoment(false), mRewardMomentClosed(false), mTextButtonPressed(false),
      mCancelPressed(false), mLoadStep(0), field_0xec(0.0f), mSpeedControlsEnabled(false),
      mLastSpeedButtons(0), mSpeedButtons(0), mLastSpeed(0), mSpeed(0), mShowGameOver(false),
      mGameOverStep(0), mTutorialDone(false), field_0x24c(0), mSpeedIconDelay(0), mSpeedIcon(0),
      mGameOver(0)
{
    s_PauseCount = 0;
    _globals.mHutTransparency = 0;
    UI_OBJECT_FUNCTORS(H2DTarget);
    mBankName = "H2DTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallDraw((UIDrawTable::DrawTablePriority)0x19);
    InstallGetVariableCommand("H2D_exists");
    InstallSetVariableCommand("H2D_SQUARE");
    InstallSetVariableCommand("H2D_PAUSE");
    InstallSetVariableCommand("H2D_SELECT");
    InstallSetVariableCommand("H2D_CANCEL");
    InstallSetVariableCommand("H2D_R2");
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x39);
    mActionMenu = new ActionMenu;
    if (_fontman.IsValid(_globals.GetGameFontID()))
        mFont = _fontman.AddRef(_globals.GetGameFontID(), 0, 0);
    mFilter = _globals.mAptViewer->PushAptButtonFilter(mBankName);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x2F);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x30);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x31);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x32);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x6);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x27);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x28);
    mActionCancelMode = false;
    mActionCancelFilter = 0;
    mSidePanel = 0;
    _gd.mHud = this;
    if (_globals.mPlayerPerson)
        _globals.mPlayerPerson->AttachToHUD(true);
    UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "H2DTarget::H2DTarget");
}

// Wii: SetSpeed; inlined on PS2.
inline void SetSimulatorSpeed(int speed)
{
    cSimulator *simulator = GetSimulator();
    simulator->mGlobals[0x10] = speed;
    simulator->UpdateSpeed();
    simulator->field_0xa0 = 0.0f;
}

// Wii's name. The speeds are cSimulator's (SimSpeed) and -4, paused: 30 times normal while the
// whole family sleeps, 5 times while the button is held.
void H2DTarget::UpdateSpeedControls()
{
    if (!mSpeedControlsEnabled || _gd.IsAuthorMode())
        return;
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    mLastSpeedButtons = mSpeedButtons;
    mSpeedButtons &= 4;
    if (controller->GetCmdDown(0x27, mFilter))
        mSpeedButtons |= 1;
    if (controller->GetCmdDown(0x28, mFilter))
        mSpeedButtons |= 2;
    mLastSpeed = mSpeed;
    if (GetObjectModule()->IsFamilyMemberAwakeAndVisible() ||
        (_globals.mPictureInPicture->mActive && _globals.mPictureInPicture->field_0x120))
        mSpeed = 0;
    else
        mSpeed = -3;
    if (mSpeedButtons & 1)
        mSpeed = -4;
    else if (mSpeed != -3 && (mSpeedButtons & 2))
        mSpeed = -2;
    if (mSpeed == -2 && !_globals.mFastForwardEnable)
        mSpeed = 0;
    switch (mSpeed) {
    case -4:
        DisplayFastForwardState(3);
        break;
    case -2:
        DisplayFastForwardState(1);
        break;
    case -3:
        DisplayFastForwardState(2);
        break;
    }
    if (mLastSpeed != mSpeed) {
        u32 sound = 0;
        if (mSpeed == -4) {
            sound = 0x5D6996BB;
            IncPauseInline(false);
        } else {
            if (mLastSpeed == -4)
                ReleasePause(false);
            if (mSpeed == -3 || mSpeed == -2) {
                sound = 0xB367F797;
            } else if (mSpeed == 0) {
                sound = mLastSpeed == -2 ? 0xACFAD483 : 0xE1327588;
            }
            SetSimulatorSpeed(mSpeed);
        }
        if (sound) {
            UIAUDIO *audio = UIAUDIO::Instance();
            if (audio)
                audio->PlaySound(sound);
        }
    }
}

void H2DTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("H2D_SQUARE", name) == 0) {
        if (_globals.field_0x4c4 == 0) {
            CloseSidePanels();
            switch (mSidePanel) {
            case 1:
                if (mRelationships) {
                    mSidePanel = 2;
                    mRelationships->ShowRelationshipSidePanel();
                    UIAUDIO::Instance()->PlaySound(0x64AC15);
                }
                break;
            case 2:
                mSidePanel = 0;
                UIAUDIO::Instance()->PlaySound(0xA9FA57FC);
                break;
            case 0:
            default:
                if (mMotives) {
                    mSidePanel = 1;
                    mMotives->ShowMotives();
                    UIAUDIO::Instance()->PlaySound(0xCD34ABDC);
                }
                break;
            }
        }
    } else if (strcmp("H2D_PAUSE", name) == 0) {
        if (_globals.field_0x4c4 == 0 &&
            (_globals.mG2D == 0 || (!_globals.mG2D->mActive && !_globals.mG2D->mSpawned))) {
            UIDB::UIDBSetInt("PlayerNumber", 0);
            cXPerson *person = _globals.GetSelectedPerson();
            if (person) {
                Neighbor *neighbor =
                    GetNeighborhood()->FindNeighborByGUID(person->GetGUID());
                u16 first[256];
                u16 last[256];
                first[0] = 0;
                last[0] = 0;
                if (neighbor) {
                    const BString2 &firstName = neighbor->GetSelector()->GetUserName();
                    const BString2 &lastName = neighbor->GetSelector()->GetUserLastName();
                    if (firstName.length())
                        ewcscpy(first, firstName.c_str());
                    if (lastName.length())
                        ewcscpy(last, lastName.c_str());
                    UIDB::UIDBSetString("Player1FirstName", first);
                    UIDB::UIDBSetString("Player1LastName", last);
                }
            }
            if (!(_globals.mCameraDirector && _globals.mCameraDirector->IsInControl() &&
                  _globals.mCameraDirector->GetLetterBox()) &&
                mSimSwitcher && !mSimSwitcher->IsSimSwitcherActive() &&
                !StateMachineFlow::IsFlowRequestPending())
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1A);
        }
    } else if (strcmp("H2D_SELECT", name) == 0) {
        if (_globals.field_0x4c4 == 0 && mAction && mActionCancelMode)
            mAction->CancelCurrentObject();
    } else if (strcmp("H2D_CANCEL", name) == 0) {
        if (!mCancelPressed) {
            field_0xd8 = 0;
            mCancelPressed = true;
        }
    } else if (strcmp("H2D_R2", name) == 0) {
        if (_globals.mHouse) {
            UIAUDIO::Instance()->PlaySound(0x64AC15);
            _globals.mHouse->SetNextWallMode();
        }
    } else if (strcmp("KFTNotifyComplete", name) == 0) {
        mTutorialDone = true;
    }
}

// Frames since the HUD was made: each side panel gets one in six. And the seconds until the
// game-over sequence moves on. Names ours.
extern int s_FrameCount;    // 0x4997F0
extern f32 s_GameOverTimer; // 0x4997F4

void H2DTarget::Update()
{
    if (mLoadStep < 100) {
        switch (mLoadStep) {
        case 0:
            IncPause(false);
            if (mSimSwitcher == 0)
                mSimSwitcher = new SWSTarget;
            break;
        case 1:
            if (mMotives == 0)
                mMotives = new MOTTarget;
            break;
        case 2:
            if (mRelationships == 0)
                mRelationships = new RSPTarget;
            break;
        case 3:
            break;
        case 4:
            if (mMood == 0)
                mMood = new MODTarget;
            break;
        case 5:
            if (mModeless == 0)
                mModeless = new MDITarget;
            break;
        case 6:
            mLoadStep = 100;
            ReleasePause(false);
            EnableSpeedControls(true);
            break;
        default:
            if (mLoadStep >= 15)
                mLoadStep = 100;
            break;
        }
        mLoadStep++;
        return;
    }
    UpdateSpeedControls();
    field_0xec += _dt;
    int turn = ++s_FrameCount % 6;
    if (_globals.mPlayerPerson) {
        switch (turn) {
        case 0:
            if (mMood)
                mMood->UpdateMood();
            break;
        case 1:
        case 2:
            if (mRelationships)
                mRelationships->UpdateRelationshipSidePanel();
            break;
        case 4:
            if (mMotives)
                mMotives->UpdateMotiveBars(false);
            break;
        case 3:
        case 5:
            break;
        }
        EController *controller = _pCtrlMan->GetPlayerController();
        if (mSidePanel == 1 || mSidePanel == 2) {
            bool pressed = controller && controller->GetCmdDown(0x31, mFilter);
            if (mSidePanel == 2) {
                if (mTextButtonPressed != pressed && mRelationships) {
                    mTextButtonPressed = pressed;
                    mRelationships->SetTextButtonPressed(pressed);
                    mMood->SetTextButtonPressed(mTextButtonPressed);
                }
            } else if (mSidePanel == 1) {
                if (mTextButtonPressed != pressed && mMotives) {
                    mTextButtonPressed = pressed;
                    mMotives->SetTextButtonPressed(pressed);
                    mMood->SetTextButtonPressed(mTextButtonPressed);
                }
            }
        }
        bool cancel;
        if (controller && controller->GetCmdDown(6, mFilter))
            cancel = true;
        else
            cancel = false;
        if (cancel != mCancelPressed) {
            if (!cancel) {
                bool notify = true;
                if (_globals.mPlayerPerson && mActionMenu &&
                    _globals.mPlayerPerson->CancelLastAction()) {
                    mActionMenu->SetBackdrop(true);
                    UIAUDIO::Instance()->PlaySound(0x48AE94F);
                    notify = false;
                    InteractorModule::InteractorManager *manager =
                        InteractorModule::InteractorManager::GetSingleton();
                    if (manager->IsInitialized()) {
                        InteractorModule::DirectInteractor *interactor =
                            (InteractorModule::DirectInteractor *)manager->GetPlayerInteractor(0, 0);
                        if (interactor)
                            interactor->ClearUsingEdithMenu();
                    }
                }
                if (notify)
                    GetSimulator()->NotifySimOfCancel();
            }
            mCancelPressed = cancel;
        }
        if (mSpeedIconDelay > 0) {
            if (--mSpeedIconDelay == 0)
                DisplayFastForwardState(0);
        }
    }
    if (mThoughtBalloon)
        mThoughtBalloon->UpdateIntroThoughtBalloon();
    if (mRewardMomentClosed) {
        if (field_0xac) {
            delete field_0xac;
            field_0xac = 0;
        }
        mRewardMomentClosed = false;
        ReleasePause(false);
    }
    if (mRewardMoment && !_globals.mG2D->mSpawned) {
        field_0xac = new RMDTarget(field_0xbc, field_0xc0);
        mRewardMoment = false;
    }
    if (ShouldH2DBeVisible()) {
        if (!mMood->IsMoodActive()) {
            mMood->ShowMood();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
        }
    } else {
        if (mMood->IsMoodActive()) {
            mMood->HideMood();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
        }
        if (mMotives) {
            mMotives->HideMotives();
            mMood->HideMood();
        }
        if (mRelationships)
            mRelationships->HideRelationshipSidePanel();
    }
    if (_globals.mG2D->mActive)
        DisplayFastForwardState(0);
    if (mThoughtBalloon && mThoughtBalloon->GetUserReadTime() < -5.0f) {
        delete mThoughtBalloon;
        mThoughtBalloon = 0;
    }
    if (mTutorialDone && field_0xb4) {
        delete field_0xb4;
        field_0xb4 = 0;
        ReleasePause(false);
        mTutorialDone = false;
    }
    if (!_gd.IsAuthorMode() && mGameOver) {
        if (!GetSimulator()->IsPausedAtAllOutOfLine()) {
            switch (mGameOverStep) {
            case 0:
                s_GameOverTimer = 0.0001f;
                mGameOverStep++;
                break;
            case 1:
                s_GameOverTimer -= _dt;
                if (s_GameOverTimer < 0.0f)
                    mGameOverStep++;
                break;
            case 2:
                _globals.mAptViewer->PopAptButtonFilter(mFilter);
                mFilter = pushAptButtonFilterALL(mBankName);
                s_GameOverTimer = 60.0f;
                UnInstallSetVariableCommand("H2D_SQUARE");
                UnInstallSetVariableCommand("H2D_PAUSE");
                UnInstallSetVariableCommand("H2D_SELECT");
                UnInstallSetVariableCommand("H2D_CANCEL");
                UnInstallSetVariableCommand("H2D_R2");
                EnableSpeedControls(false);
                mGameOverStep++;
                break;
            case 3: {
                mShowGameOver = true;
                EController *controller = _pCtrlMan->GetPlayerController();
                if (controller && controller->GetCmdDown(7, mFilter))
                    mGameOverStep++;
                if (s_GameOverTimer < 54.0f) {
                    controller = _pCtrlMan->GetPlayerController();
                    if (controller &&
                        (controller->GetCmdDown(5, mFilter) || controller->GetCmdDown(6, mFilter)))
                        mGameOverStep++;
                    s_GameOverTimer = 30.0f;
                }
                s_GameOverTimer -= _dt;
                break;
            }
            case 4:
            default:
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
                break;
            }
        }
    } else {
        mGameOverStep = 0;
    }
}
