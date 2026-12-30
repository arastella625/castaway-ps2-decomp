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
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/EGlobal.h"
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/statemachine/StateMachineFlow.h"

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

inline void InteractorModule::DirectInteractor::SetLeftArrowInline(bool on)
{
    if (_gd.mHud && _gd.mHud->mActionMenu)
        _gd.mHud->mActionMenu->mArrowLeft = on;
}

void InteractorModule::DirectInteractor::SetLeftArrow(bool on)
{
    SetLeftArrowInline(on);
}

inline void InteractorModule::DirectInteractor::SetRightArrowInline(bool on)
{
    if (_gd.mHud && _gd.mHud->mActionMenu)
        _gd.mHud->mActionMenu->mArrowRight = on;
}

void InteractorModule::DirectInteractor::SetRightArrow(bool on)
{
    SetRightArrowInline(on);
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

inline void InteractorModule::DirectInteractor::ClearCancelTimerInline()
{
    mCancelTimer = 0.0f;
    mCancelTimerOn = 0;
}

void InteractorModule::DirectInteractor::ClearCancelTimer()
{
    ClearCancelTimerInline();
}

// A Sim on its way somewhere drops everything; otherwise it finishes what it is doing.
inline void InteractorModule::DirectInteractor::CancelQueuedActionsInline()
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

void InteractorModule::DirectInteractor::CancelQueuedActions()
{
    CancelQueuedActionsInline();
}

#ifdef NON_MATCHING
// 21 of 161 words differ (dd.py: 140 aligned): the saved registers rotate (the game keeps
// &_globals in s1, the command in s2 and the Sim in s3; here the command, the Sim, then
// &_globals), and IsInControl's test becomes sltu where the game moves canSwitch's 1 and uses
// movz. Tried: a globals pointer or reference (104), canSwitch as int or declared first, the
// command copied to an int, and the pet test as an inline helper (120).
// Nothing while there is no player Sim or a flow change is pending. Command 0 (a pet only when
// pets are selectable) marks the press; 0x17 toggles the hut's transparency; 0x12 opens the Sim
// switcher once a cancellable camera lets go; 4 cancels every action; 0x1C, PS2 only, asks for
// flow state 0xD when the HUD and the dialog layer are idle. Any press but 0x12 while the cancel
// timer runs cancels the queued actions.
void InteractorModule::DirectInteractor::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    if (StateMachineFlow::IsFlowRequestPending())
        return;
    if (command == 0 && (!person->IsPet() || _globals.mEnablePlayerSelectablePets)) {
        field_0x30 = 1;
    } else if (command == 0x17) {
        if (_gd.mHud)
            _gd.mHud->ToggleHutObjectTransparency();
    } else if (command == 0x12) {
        bool canSwitch = true;
        CameraDirector *director = _globals.mCameraDirector;
        if (director && director->IsInControl()) {
            // Wii: CanCancel.
            if (director->mMode)
                director->ReleaseCurrentCamera();
            else
                canSwitch = false;
        }
        if (canSwitch && !_gd.mG2DShown && _gd.mHud && _gd.mHud->mSimSwitcher && !mSimSwitcherOn) {
            mSimSwitcherOn = 1;
            field_0x9c = 0x1e;
            _gd.mHud->ActivateSimSwitcher();
        }
    } else if (command == 4) {
        person->CancelAllActions();
        mInObjectMenu = 0;
    } else if (command == 0x1c) {
        if (_gd.mHud && !_gd.mHud->ShouldH2DBeVisible())
            return;
        G2DTarget *g2d = _globals.mG2D;
        bool busy = false;
        if (g2d->mState)
            busy = g2d->mState != 3;
        if (busy)
            return;
        if (g2d->IsG2DSpawned())
            return;
        if (!StateMachineFlow::IsFlowRequestPending())
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xd);
    }
    if (command != 0x12 && mCancelTimerOn && (!person->IsPet() || _globals.mEnablePlayerSelectablePets)) {
        ClearCancelTimerInline();
        CancelQueuedActionsInline();
    }
}
#endif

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

InteractorModule::DirectInteractor::~DirectInteractor()
{
    if (mSimSwitcherOn && _gd.mHud && _gd.mHud->mSimSwitcher)
        _gd.mHud->DeactivateSimSwitcher();
    _gd.GetPlayerPiMenu()->InitDirectControlData();
}

// The arrows show that the menu has another object on that side of the current one.
void InteractorModule::DirectInteractor::ResetDisplayArrows(TNodeList<IBaseSimInstance *> &objects,
                                                            NLIteratorPtrType *&current)
{
    SetLeftArrowInline(objects.Head() != current);
    SetRightArrowInline(objects.Tail() != current);
}

// The highlighted objects; what the Sim carries goes first, when it has a menu at all.
void InteractorModule::DirectInteractor::GetInteractionMenuObjects(TNodeList<IBaseSimInstance *> &objects)
{
    _globals.mHouse->mObjects->GetObjectsWithCursorHighlight(8, objects);
    ObjectSlot *slot = _globals.mPlayerPerson->GetObjectSlotOutOfLine(0);
    if (slot && slot->mObjectID) {
        cXObject *carried = GetObjectModule()->GetObjectFromID(slot->mObjectID);
        IBaseSimInstance *instance = carried->GetISimInstance();
        for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
            if (objects.GetValue(node) == instance) {
                objects.Remove(node);
                break;
            }
        }
        IBaseSimInstance *first = carried->GetISimInstance();
        if (first->Slot39())
            objects.AddHead(first);
    }
}

void InteractorModule::DirectInteractor::ExecuteObjectActionMenu(cXObject *object)
{
    if (!mAutonomous && _gd.mHudTarget && _gd.mHudTarget->IsMenuAvailable()) {
        TNodeList<IBaseSimInstance *> objects(true);
        objects.AddTail(object->GetISimInstance());
        FlashPiMenu *menu = _gd.mPlayer.GetPiMenu();
        if (menu && menu->CreateObjectMenuFromObjList(objects))
            mInObjectMenu = 1;
        objects.RemoveAll();
        ResetInputState();
    }
}

// CameraDirector::IsInControl, with its test in one piece.
static inline bool IsInControl(const CameraDirector *director)
{
    bool inControl = false;
    if (director->mState && director->mState != 8)
        inControl = true;
    return inControl;
}

// Command 0x12 held opens the Sim switcher, once a running camera sequence lets go.
void InteractorModule::DirectInteractor::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    if (!_globals.mPlayerPerson)
        return;
    if (StateMachineFlow::IsFlowRequestPending())
        return;
    if (command != 0x12)
        return;
    if (field_0x9c >= 10)
        return;
    field_0x9c = 10;
    bool open = true;
    CameraDirector *director = _globals.mCameraDirector;
    if (director && IsInControl(director)) {
        if (director->mMode)
            director->ReleaseCurrentCamera();
        else
            open = false;
    }
    if (open && !mSimSwitcherOn && _globals.mPlayerPerson && !_gd.mG2DShown
        && _gd.mHud->mSimSwitcher && _gd.mHud) {
        _gd.mHud->ActivateSimSwitcher();
        mSimSwitcherOn = 1;
    }
}

// Takes the pad, the marker and the Sim the player has selected.
void InteractorModule::DirectInteractor::OnStart(const InteractorParams *params)
{
    const InteractorInputManager::ButtonSemantic buttons[] = {
        {5, (InteractorInputManager::InteractorCommand)0},
        {0xd, (InteractorInputManager::InteractorCommand)0x12},
        {0xa, (InteractorInputManager::InteractorCommand)0x1c},
        {6, (InteractorInputManager::InteractorCommand)4},
        {0x1c, (InteractorInputManager::InteractorCommand)0x17},
    };
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)0x15},
        {0, 1, (InteractorInputManager::InteractorCommand)0x16},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    InteractorManager::GetInputManagerOutOfLine()->OpenSession(0, this, 5, buttons, 4, sticks,
                                                               "DirectInteractor", 90);
    SetupCamera();
    field_0x74 = 0;
    mPos = s_invalidPos;
    mPerson = _globals.mPlayerPerson;
    ResetInputState();
    mPlumbBob = PlumbBob::GetPlumbob();
    mPlumbBob->SetBobbing(true);
    mPlumbBob->SetRotating(true);
    ResetIdleTime();
    field_0x78 = 0;
    ClearCancelTimer();
    if (mPerson)
        SendNeutralFreeMoveInput();
}

// Wii: GetPlayerPiMenu()->ResetDirectControlData(), inlined on PS2.
void InteractorModule::DirectInteractor::ClearUsingEdithMenu()
{
    mInObjectMenu = 0;
    FlashPiMenu *menu = _gd.GetPlayerPiMenu();
    if (menu)
        menu->InitDirectControlData();
}
