#include "game/interactor/DirectInteractor.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core/Lot.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/EGlobal.h"

// FloorPainter's shape: both calls stay out of line.
void InteractorModule::DirectInteractor::OnCreate()
{
    InteractorManager::GetVisualizerOutOfLine()->CreateResources(*this);
}

void InteractorModule::DirectInteractor::OnDestroy()
{
    InteractorManager::GetVisualizerOutOfLine()->DestroyResources(*this);
}

// SimInteractor::OnStop with the flag cleared instead of set, and the session closed through
// the out-of-line copies.
void InteractorModule::DirectInteractor::OnStop()
{
    _globals.field_0x170[mPlayer] = 0;
    InteractorManager::GetInputManagerOutOfLine()->CloseSessionOutOfLine(mPlayer);
    mPlumbBob = PlumbBob::GetPlumbob();
    if (mPlumbBob)
        mPlumbBob->SetState(3);
}

// Wii: the cursor sits on the plumb bob when there is one (PhysicsGetPos, inlined).
void InteractorModule::DirectInteractor::GetInteractorInfo(InteractorInfo &info)
{
    PlumbBob *bob = mPlumbBob;
    if (bob) {
        info.x = bob->mPos.x;
        info.y = bob->mPos.y;
    }
    info.extents = mExtents;
}

void InteractorModule::DirectInteractor::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.PreDraw(*this);
}

void InteractorModule::DirectInteractor::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

void InteractorModule::DirectInteractor::ResetInputState()
{
    Interactor::ResetInputState();
    field_0x30 = 0;
}

float InteractorModule::DirectInteractor::GetSelectionRadius()
{
    return 1.0f;
}

void InteractorModule::DirectInteractor::StopInObjectMenu()
{
    mInObjectMenu = 0;
    if (_gd.mHudTarget)
        _gd.mHudTarget->CloseMenu(false);
}

// Wii: the action goes to its own Sim's queue; there is no test of the person.
int InteractorModule::DirectInteractor::ChooseAction(Interaction *action)
{
    mInObjectMenu = 0;
    if (!action)
        return 0;
    return ((cXPerson *)action->GetPerson())->AddAction(action);
}

// Autonomy takes over the Sim, so the HUD's open menu closes.
void InteractorModule::DirectInteractor::SetAutonomous()
{
    mAutonomous = 1;
    if (_gd.mHudTarget)
        _gd.mHudTarget->CloseMenu(false);
}

void InteractorModule::DirectInteractor::SetAdvanceRightISim(cXObject *object)
{
    if (object)
        mAdvanceRightISim = object->GetISimInstance();
}

void InteractorModule::DirectInteractor::SetAdvanceLeftISim(cXObject *object)
{
    if (object)
        mAdvanceLeftISim = object->GetISimInstance();
}

void InteractorModule::DirectInteractor::SetExpandedMenuISim(cXObject *object)
{
    if (object)
        mExpandedMenuISim = object->GetISimInstance();
}

void InteractorModule::DirectInteractor::SetLeftArrow(bool on)
{
    if (_gd.mHud && _gd.mHud->mActionMenu)
        _gd.mHud->mActionMenu->mArrowLeft = on;
}

void InteractorModule::DirectInteractor::SetRightArrow(bool on)
{
    if (_gd.mHud && _gd.mHud->mActionMenu)
        _gd.mHud->mActionMenu->mArrowRight = on;
}

// Wii: the simulator's speed multiplier is 0.
bool InteractorModule::DirectInteractor::IsSimulatorPaused()
{
    return GetSimulator()->field_0x98 == 0.0f;
}

void InteractorModule::DirectInteractor::StartCancelTimer()
{
    mCancelTimerOn = 1;
    mCancelTimer = 0.0f;
}

void InteractorModule::DirectInteractor::ClearCancelTimer()
{
    mCancelTimer = 0.0f;
    mCancelTimerOn = 0;
}

// A Sim on its way somewhere drops everything; otherwise it finishes what it is doing.
void InteractorModule::DirectInteractor::CancelQueuedActions()
{
    if (mPerson) {
        SAnimator2 *animator = (SAnimator2 *)mPerson->mAnimator;
        if (animator && animator->IsRouting()) {
            mPerson->CancelAllActions();
            mInObjectMenu = 0;
        } else {
            mPerson->CancelAllButLastActions();
        }
    }
}

// The limit is 100000 seconds, so holding the button never cancels.
bool InteractorModule::DirectInteractor::CheckCancelTimer()
{
    if (mCancelTimerOn == 1) {
        mCancelTimer += _dt;
        if (mCancelTimer > 100000.0f)
            return true;
    }
    return false;
}

void InteractorModule::DirectInteractor::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
    if (command == 0) {
        field_0x30 = 0;
    } else if (command == 0x15) {
        mAxis[0].x = 0.0f;
    } else if (command == 0x16) {
        mAxis[0].y = 0.0f;
    } else if (command == 15) {
        mAxis[1].x = 0.0f;
    } else if (command == 16) {
        mAxis[1].y = 0.0f;
    } else if (command == 0x12) {
        if (mSimSwitcherOn && _gd.mHud && _gd.mHud->mSimSwitcher) {
            mSimSwitcherOn = 0;
            field_0x9c = 0;
            _gd.mHud->DeactivateSimSwitcher();
        }
    }
}

// The left stick does nothing for a pet, unless enable_player_selectable_pets is on.
void InteractorModule::DirectInteractor::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    if (command == 0x15 && (!UISimulatorSupport::SelectedSimIsPet() || _globals.mEnablePlayerSelectablePets)) {
        mAxis[0].x = value;
        field_0xa4 = 1;
    } else if (command == 0x16 && (!UISimulatorSupport::SelectedSimIsPet() || _globals.mEnablePlayerSelectablePets)) {
        mAxis[0].y = value;
        field_0xa4 = 1;
    } else if (command == 15) {
        mAxis[1].x = value;
    } else if (command == 16) {
        mAxis[1].y = value;
    }
}

void InteractorModule::DirectInteractor::SetupCamera()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    mCamera = camera;
    if (camera)
        camera->SetMode((ESimsCam::CameraMode)1);
}

// The Sim stops being on its own, and one idling in state 10 goes to state 9.
void InteractorModule::DirectInteractor::ResetIdleTime()
{
    if (!_globals.mPlayerPerson || !_globals.mPlayerPerson->IsPet() || _globals.mEnablePlayerSelectablePets) {
        mIdleTime = 0.0f;
        if (mAutonomous)
            mAutonomous = 0;
        if (_globals.mPlayerPerson) {
            SAnimator2 *animator = (SAnimator2 *)_globals.mPlayerPerson->mAnimator;
            if (animator && animator->GetAnimState() == 10)
                animator->SetDesiredAnimState(9);
        }
    }
}
