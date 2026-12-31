// The game calls CTilePt's out-of-line copies here.
#define CTILEPT_DECLARE_ONLY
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
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/ISimInstance.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/statemachine/StateMachineFlow.h"
#include "engine/utility/Intersect.h"
#include "common/FastSqrt.h"
#include "game/level/EBaseInstance.h"

extern "C" {
f32 cosf(f32 x);
f32 sinf(f32 x);
}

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
        info.pos.x = bob->mPos.x;
        info.pos.y = bob->mPos.y;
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
void InteractorModule::DirectInteractor::ResetDisplayArrows(TNodeList<ISimInstance *> &objects,
                                                            NLIteratorPtrType *&current)
{
    SetLeftArrowInline(objects.Head() != current);
    SetRightArrowInline(objects.Tail() != current);
}

// The highlighted objects; what the Sim carries goes first, when it has a menu at all.
void InteractorModule::DirectInteractor::GetInteractionMenuObjects(TNodeList<ISimInstance *> &objects)
{
    _globals.mHouse->mObjects->GetObjectsWithCursorHighlight(8, objects);
    ObjectSlot *slot = _globals.mPlayerPerson->GetObjectSlotOutOfLine(0);
    if (slot && slot->mObjectID) {
        cXObject *carried = GetObjectModule()->GetObjectFromID(slot->mObjectID);
        ISimInstance *instance = carried->GetISimInstance();
        for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
            if (objects.GetValue(node) == instance) {
                objects.Remove(node);
                break;
            }
        }
        ISimInstance *first = carried->GetISimInstance();
        if (first->HasInteractions())
            objects.AddHead(first);
    }
}

void InteractorModule::DirectInteractor::ExecuteObjectActionMenu(cXObject *object)
{
    if (!mAutonomous && _gd.mHudTarget && _gd.mHudTarget->IsMenuAvailable()) {
        TNodeList<ISimInstance *> objects(true);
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

// The nearby objects the Sim can act on light up: those within five tiles in the lists of the
// Sim's tile, and the people within one and a half with nothing between. The one the action menu
// is open on gets its own bit, unless it is what the Sim carries and nothing else is lit.
void InteractorModule::DirectInteractor::UpdateObjectHighlights(EIObjectMan *man)
{
    man->TurnOffAllHighlights(0);
    man->TurnOffAllHighlights(1);
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    if (mPerson != person)
        mPerson = person;
    if (mPerson && mPerson->CountActions(true) > 0)
        return;
    if (GetSimulator()->IsPausedAtAllOutOfLine())
        return;
    InfluenceMap::ObjectList *list = GetFixedWorld()->mInfluenceMap->GetObjectList((int)mPos.y, (int)mPos.x);
    if (!list)
        return;
    cXObject *selected = 0;
    if (_gd.mHud && _gd.mHud->mActionMenu)
        selected = _gd.mHud->mActionMenu->GetSelectedObject();
    if (selected) {
        int lit = 0;
        for (cXObject **i = list->begin(); i != list->end(); ++i) {
            cXObject *object = *i;
            ISimInstance *instance = object->GetISimInstance();
            if (ShouldHighlightObject(object, 5.0f)) {
                instance->SetHighlight(8, true);
                lit++;
            }
            instance->PropigateFlagsToSubModels();
        }
        s16 id = _globals.mPlayerPerson->GetObjectSlotOutOfLine(0)->mObjectID;
        cXObject *carried = GetObjectModule()->GetObjectFromID(id);
        ISimInstance *instance = selected->GetISimInstance();
        if (instance && (!carried || instance != carried->GetISimInstance() || lit)) {
            if (instance->HasInteractions())
                instance->SetHighlight(1, true);
        }
    }
    for (cXObject **i = list->begin(); i != list->end(); ++i) {
        cXObject *object = *i;
        if (ShouldHighlightObject(object, 5.0f)) {
            mNumHighlighted++;
            ISimInstance *instance = object->GetISimInstance();
            instance->SetHighlight(8, true);
            instance->PropigateFlagsToSubModels();
        }
    }
    int count = GetObjectModule()->GetNumPeople();
    for (int i = 0; i < count; i++) {
        cXPerson *other = GetObjectModule()->GetPeople(i);
        if (other)
            other->GetISimInstance()->SetHighlight(8, false);
        if (ShouldHighlightObject(other, 1.5f)) {
            EVec2 to;
            to.x = other->GetLocationRef().mY * 0.0625f;
            to.y = other->GetLocationRef().mX * 0.0625f;
            cXPerson *player = _globals.mPlayerPerson;
            EVec2 from;
            from.x = player->GetLocationRef().mY * 0.0625f;
            from.y = player->GetLocationRef().mX * 0.0625f;
            EVec2 hit;
            if (!CollisionMap::DoesCollideEnvironment(from, to, 0.0625f, false, false, false, hit, 0)) {
                mNumHighlighted++;
                ISimInstance *instance = other->GetISimInstance();
                instance->SetHighlight(8, true);
                instance->PropigateFlagsToSubModels();
            }
        }
    }
}

// EVec3's minus for a first point on the floor. The game has -b.z where operator- gives a.z - b.z
// with a.z loaded, and only as a function of its own does it keep the order of the loads.
inline EVec3 OffsetFromFloor(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.x - b.x, a.y - b.y, -b.z);
}

// Whether an object is close enough, in front of the Sim, and has something to offer. A pet counts
// from twice as far, and as a box half a tile around its own position.
bool InteractorModule::DirectInteractor::ShouldHighlightObject(cXObject *object, f32 radius)
{
    cXPerson *person = _globals.mPlayerPerson;
    bool result = false;
    if (!person)
        return false;
    f32 reach = radius;
    ISimInstance *instance = object->GetISimInstance();
    bool pet = false;
    if (instance->mObject->IsPerson()) {
        pet = ((ESim *)instance)->IsPet();
        if (pet)
            reach *= 2.0f;
    }
    FTilePt location = object->GetAverageLocation();
    EVec3 pos(location.mY * 0.0625f, location.mX * 0.0625f, 0.0f);
    EVec3 offset = OffsetFromFloor(pos, mPos);
    if (offset.MagSq() < reach * reach) {
        ISimInstance *instance = object->GetISimInstance();
        // The EBaseInstance part, after the four bytes of EStorable.
        EBound3 bounds;
        bounds = *((EBaseInstance *)((EStorable *)instance + 1))->GetBounds();
        if (pet) {
            EVec3 center;
            instance->GetPos(center);
            EVec3 min(center.x - 0.5f, center.y - 0.5f, center.z - 0.5f);
            EVec3 max(center.x + 0.5f, center.y + 0.5f, center.z + 0.5f);
            bounds.mMin = min;
            bounds.mMax = max;
        }
        f32 angle = ((SAnimator *)person->mAnimator)->GetRealDir() + 1.5707964f;
        EVec2 direction(cosf(angle), sinf(angle));
        if (IsRectTouchingArc(*(EVec2 *)&mPos, direction, mReach, *(EVec2 *)&bounds.mMin,
                              *(EVec2 *)&bounds.mMax))
            result = instance->HasInteractions();
    } else {
        result = false;
    }
    return result;
}

inline void InteractorModule::DirectInteractor::SendNeutralFreeMoveInputInline()
{
    if (mPerson) {
        SAnimator2 *animator = (SAnimator2 *)mPerson->mAnimator;
        if (animator) {
            animator->SetDesiredFacing(-10000.0f);
            animator->SetDesiredAnimState(9);
        }
    }
}

// The Sim stands still: no facing, animation state 9.
void InteractorModule::DirectInteractor::SendNeutralFreeMoveInput()
{
    SendNeutralFreeMoveInputInline();
}

// Wii's name: 9 stands still, 13 walks and 14 runs, which takes the stick nearly all the way.
static inline int GetDesiredAnimState(bool still, const EVec2 &stick)
{
    f32 length;
    if (still || (length = fastsqrtf(stick.x * stick.x + stick.y * stick.y)) <= 0.0f)
        return 9;
    if (length <= 0.98f * 0.98f)
        return 13;
    return 14;
}

// The stick turns the Sim and says whether it walks or runs.
void InteractorModule::DirectInteractor::InterpretFreeMoveInput()
{
    if (mPerson) {
        SAnimator2 *animator = (SAnimator2 *)mPerson->mAnimator;
        int state = GetDesiredAnimState(field_0x44, mAxis[0]);
        f32 facing;
        if (state != 9) {
            f32 stickAngle = 0.0f;
            facing = GetCameraRelativeStickAngle(mAxis[0], mCamera, &stickAngle);
        } else {
            facing = -10000.0f;
        }
        animator->SetDesiredFacing(facing);
        animator->SetDesiredAnimState(state);
    }
}

static inline bool IsOutOfBounds(const cFixedWorld *world, const CTilePt &tile)
{
    return world->OutOfBounds(tile);
}

// The interactor starts where the Sim is, once the Sim is on the lot.
bool InteractorModule::DirectInteractor::InitPlayerPos()
{
    EVec3 pos;
    bool result = true;
    FTilePt location = mPerson->GetLocationRef();
    pos.z = 0.0f;
    pos.y = location.mX * 0.0625f;
    pos.x = location.mY * 0.0625f;
    FTilePt tile((int)pos.y, (int)pos.x);
    tile.CenterOnTile();
    if (!field_0x88) {
        bool inside = !IsOutOfBounds(GetFixedWorld(), CTilePt(tile, 0));
        if (inside && mPlumbBob) {
            field_0x88 = 1;
            if (mPos == s_invalidPos) {
                mPos = pos;
                mPos.z = 0.0f;
            }
        }
    }
    if (!IsPosOutsideWorld(pos)) {
        field_0x74 = 1;
        mPos = pos;
        mSnapPending = 0;
    } else {
        result = false;
    }
    return result;
}

// Which sticks are centred.
inline void InteractorModule::DirectInteractor::ParseControls()
{
    field_0x44 = 0;
    field_0x48 = 0;
    if (CallFabsf(mAxis[0].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[0].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x44 = 1;
    if (CallFabsf(mAxis[1].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[1].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x48 = 1;
}

inline bool InteractorModule::DirectInteractor::CameraDirectorPermitsDirectControl()
{
    bool permits = true;
    if (!mCamera || IsCameraDirectorInControl())
        permits = false;
    return permits;
}

inline void InteractorModule::DirectInteractor::UpdateControlStatus()
{
    mControlStatus = 1;
    if (!CameraDirectorPermitsDirectControl())
        mControlStatus = 3;
    else if (mSnapPending)
        mControlStatus = 2;
    else if (mPerson) {
        if (!((SAnimator2 *)mPerson->mAnimator)->IsDirectControlEnabled())
            mControlStatus = 0;
    }
}

inline void InteractorModule::DirectInteractor::UpdateInteractorPos()
{
    if (mPerson)
        mPos = mPerson->mAnimator->GetEngineFormatPos();
}

inline void InteractorModule::DirectInteractor::SetVelocityModifiers()
{
    if (mPerson) {
        SAnimator2 *animator = (SAnimator2 *)mPerson->mAnimator;
        animator->SetCameraZoomRatio(mCamera->GetCurZoomRatio());
    }
}

inline void InteractorModule::DirectInteractor::UpdatePlumbBob()
{
    EVec3 pos;
    GetPersonPosition(&pos, mPerson, false, true);
    SAnimator2 *animator = (SAnimator2 *)mPerson->mAnimator;
    if (animator) {
        f32 z = pos.z;
        animator->GetBonePos((SAnimator::BoneIdx)2, pos);
        pos.z = z;
    }
    mPlumbBob->SetState(3);
    mPlumbBob->SetTargetPos(&pos);
    mPlumbBob->Update(mPlayer);
    mPlumbBob->GetExtents(mExtents);
    if (mPlumbBob->GetParticleVisibility())
        IsSimulatorPaused();
    else
        IsSimulatorPaused();
}

// RayInteractor's, with this class's fields.
inline bool InteractorModule::DirectInteractor::ShouldCloseSimSwitcher()
{
    bool close = false;
    if (!_globals.mPlayerPerson || _gd.mG2DShown) {
        close = true;
    } else if (field_0x9c > 0) {
        field_0x9c--;
        if (field_0x9c == 0)
            close = true;
    }
    return close;
}

// Wii: ENodeList::Next. It reads the pointer through a cast, so the compiler can't rule out that
// the read is of the caller's own position, and that one stays in memory while a loop steps it.
static inline NLIteratorPtrType *Next(NLIteratorPtrType *node)
{
    return *(NLIteratorPtrType **)&node->mNext;
}

// Wii: G2DTarget::HasPendingTransition.
static inline bool HasPendingTransition(const G2DTarget *g2d)
{
    bool pending = false;
    if (g2d->mState)
        pending = g2d->mState != 3;
    return pending;
}

// One frame of direct control: idling hands the Sim to autonomy, the Sim switcher changes who is
// driven, the stick moves the Sim, and the objects in reach open, change or close the action menu.
void InteractorModule::DirectInteractor::Update(float seconds)
{
    _globals.mFastForwardEnable = field_0xa4 ^ 1;
    if (GetSimulator()->field_0xd4) {
        if (mSimSwitcherOn && _gd.mHud) {
            if (HasPendingTransition(_globals.mG2D) || _globals.mG2D->IsG2DSpawned()) {
                field_0x9c = 0;
                mSimSwitcherOn = 0;
                _gd.mHud->DeactivateSimSwitcher();
            }
        }
        return;
    }
    ParseControls();
    UpdateOutOfLine(seconds);
    if (!_globals.mPlayerPerson) {
        ResetIdleTime();
        return;
    }
    FlashPiMenu *menu = _gd.GetPlayerPiMenu();
    mPerson = _globals.mPlayerPerson;
    if (!GetSimulator()->GetGlobal(0x1e))
        ResetIdleTime();
    if (!mAutonomous && mPerson->IsPet() && !_globals.mEnablePlayerSelectablePets) {
        mPerson->SetIdlePlayerSimAutonomous();
    } else if (!mAutonomous
               && mIdleTime > (f32)(*(s8 *)&_globals.mOptionsRecon->mDelayInitiateFreeWill * 60)) {
        if (mPerson->CountActions(true) > 0) {
            ResetIdleTime();
        } else {
            ((SAnimator2 *)mPerson->mAnimator)->SetDesiredAnimState(10);
            mControlStatus = 0;
        }
    }
    if (mSimSwitcherOn && _gd.mHud) {
        cXPerson *chosen = _gd.mHud->GetSimSwitcherPlayer();
        if (chosen && chosen != mPerson) {
            _globals.SetSelectedPerson(chosen);
            if (_globals.mPlayerPerson && _globals.mPlayerPerson != mPerson) {
                if (mPerson) {
                    SAnimator2 *animator = (SAnimator2 *)mPerson->mAnimator;
                    if (animator && !animator->IsSimulatorControlled())
                        animator->StartDefaultIdle();
                    SendNeutralFreeMoveInputInline();
                }
                if (_gd.mHud)
                    _gd.mHudTarget->CloseMenu(false);
                menu->InitDirectControlData();
                mPerson = _globals.mPlayerPerson;
                FTilePt &location = _globals.mPlayerPerson->GetLocationRef();
                EVec3 pos;
                pos.x = location.mY * 0.0625f;
                pos.y = location.mX * 0.0625f;
                pos.z = 0.0f;
                SnapToPos(pos);
                StartCancelTimer();
            }
        }
        if (mSimSwitcherOn && ShouldCloseSimSwitcher()) {
            field_0x9c = 0;
            mSimSwitcherOn = 0;
            _gd.mHud->DeactivateSimSwitcher();
        }
    }
    if (!field_0x74 && !InitPlayerPos())
        return;
    if (mPlumbBob)
        mPlumbBob->ClearFrameUpdateCount();
    if (!IsSimulatorPaused()) {
        if (!mAutonomous && CheckCancelTimer()) {
            ClearCancelTimer();
            CancelQueuedActions();
        }
        if (!field_0x78
            && mIdleTime <= (f32)(*(s8 *)&_globals.mOptionsRecon->mDelayInitiateFreeWill * 60)) {
            UpdateControlStatus();
            switch (mControlStatus) {
            case 3:
                break;
            case 2:
                mSnapPending = 0;
                mPos = mSnapPos;
                SendNeutralFreeMoveInputInline();
                break;
            case 1:
                UpdateInteractorPos();
                InterpretFreeMoveInput();
                SetVelocityModifiers();
                break;
            case 0:
                UpdateInteractorPos();
                SendNeutralFreeMoveInputInline();
                break;
            }
        }
    }
    if (mAdvanceRightISim && mNumHighlighted > 1) {
        if (_gd.mHud && _gd.mHud->IsActionMenuFlashReady() && _gd.mHudTarget) {
            if (_gd.mHudTarget->IsMenuAvailable()) {
                NLIteratorPtrType *node = mMenuObjects.Head();
                ISimInstance *next = 0;
                while (node && !next) {
                    if (mAdvanceRightISim == mMenuObjects.GetValue(node)) {
                        node = Next(node);
                        if (node)
                            next = mMenuObjects.GetValue(node);
                    } else {
                        node = Next(node);
                    }
                }
                if (!next) {
                    node = mMenuObjects.Tail();
                    if (node)
                        next = mMenuObjects.GetValue(node);
                }
                ResetDisplayArrows(mMenuObjects, node);
                if (next) {
                    TNodeList<ISimInstance *> objects(true);
                    objects.AddHead(next);
                    if (menu)
                        menu->DirectControlCreateObjectMenuFromObjList(objects, true, mMoved, true);
                }
                mAdvanceRightISim = 0;
            } else if (_gd.mHud->mActionMenu && _gd.mHud->mActionMenu->IsMenuActive()) {
                _gd.mHudTarget->CloseMenu(false);
            }
        }
    } else if (mAdvanceLeftISim && mNumHighlighted > 1) {
        if (_gd.mHud && _gd.mHud->IsActionMenuFlashReady() && _gd.mHudTarget) {
            if (_gd.mHudTarget->IsMenuAvailable()) {
                NLIteratorPtrType *node = mMenuObjects.Head();
                NLIteratorPtrType *current = node;
                ISimInstance *previous = 0;
                ISimInstance *last = mMenuObjects.GetValue(node);
                while (node && !previous) {
                    if (mAdvanceLeftISim == mMenuObjects.GetValue(node)) {
                        previous = last;
                    } else {
                        current = node;
                        last = mMenuObjects.GetValue(node);
                        node = Next(node);
                    }
                }
                if (!previous) {
                    current = mMenuObjects.Head();
                    previous = mMenuObjects.GetValue(current);
                }
                ResetDisplayArrows(mMenuObjects, current);
                if (previous) {
                    TNodeList<ISimInstance *> objects(true);
                    objects.AddHead(previous);
                    if (menu)
                        menu->DirectControlCreateObjectMenuFromObjList(objects, true, mMoved, true);
                }
                mAdvanceLeftISim = 0;
            } else if (_gd.mHud->mActionMenu && _gd.mHud->mActionMenu->IsMenuActive()) {
                _gd.mHudTarget->CloseMenu(false);
            }
        }
    } else if (mExpandedMenuISim) {
        if (_gd.mHud && _gd.mHud->IsActionMenuFlashReady() && _gd.mHudTarget) {
            if (_gd.mHudTarget->IsMenuAvailable()) {
                NLIteratorPtrType *node;
                ISimInstance *expanded = 0;
                for (node = mMenuObjects.Head(); node; node = node->mNext) {
                    if (mExpandedMenuISim == mMenuObjects.GetValue(node)) {
                        expanded = mMenuObjects.GetValue(node);
                        break;
                    }
                }
                if (!expanded) {
                    node = mMenuObjects.Head();
                    if (node)
                        expanded = mMenuObjects.GetValue(node);
                }
                ResetDisplayArrows(mMenuObjects, node);
                if (expanded) {
                    TNodeList<ISimInstance *> objects(true);
                    objects.AddHead(expanded);
                    if (menu)
                        menu->DirectControlCreateObjectMenuFromObjList(objects, false, mMoved, false);
                }
                mExpandedMenuISim = 0;
            } else if (_gd.mHud->mActionMenu && _gd.mHud->mActionMenu->IsMenuActive()) {
                _gd.mHudTarget->CloseMenu(false);
            }
        }
    } else {
        mMoved = 0;
        if (field_0xa4) {
            if (!s_lastPosReady) {
                s_lastPosReady = 1;
                s_lastPos.z = 0.0f;
                s_lastPos.y = 0.0f;
                s_lastPos.x = 0.0f;
            }
            if (mPos != s_lastPos) {
                mMoved = 1;
                s_lastPos = mPos;
            }
        }
        bool canUseCarried = false;
        if (mPerson->IsCarrying() || mPerson->IsCarryingDCObject()) {
            s16 id = mPerson->GetObjectSlotOutOfLine(0)->mObjectID;
            if (id) {
                ISimInstance *instance = GetObjectModule()->GetObjectFromID(id)->GetISimInstance();
                if (instance && instance->HasInteractions())
                    canUseCarried = true;
            }
        }
        if (!GetSimulator()->IsPausedAtAllOutOfLine() && _gd.mHud && _gd.mHud->IsActionMenuFlashReady()
            && _gd.mHud->mActionMenu && _gd.mHudTarget && !mInObjectMenu && menu) {
            TNodeList<ISimInstance *> objects(true);
            GetInteractionMenuObjects(objects);
            if (mNumHighlighted && objects.GetSize() && !menu->IsExpandedMenuLocked()) {
                SetLeftArrow(false);
                SetRightArrow(objects.GetSize() > 1);
                if (_gd.mHudTarget->IsMenuAvailable()) {
                    field_0x30 = 1;
                } else if (_gd.mHud->mActionMenu->IsMenuActive()) {
                    bool different = false;
                    if (objects.GetSize() == mMenuObjects.GetSize()) {
                        bool same = true;
                        NLIteratorPtrType *i = objects.Head();
                        NLIteratorPtrType *j = mMenuObjects.Head();
                        while (i && j && same) {
                            if (objects.GetValue(i) != mMenuObjects.GetValue(j))
                                same = false;
                            i = i->mNext;
                            j = j->mNext;
                        }
                        if (!same)
                            different = true;
                    } else {
                        different = true;
                    }
                    if (different) {
                        field_0xc8 = 1;
                        _gd.mHudTarget->CloseMenu(true);
                    }
                }
            } else if (canUseCarried && !menu->IsExpandedMenuLocked()) {
                if (_gd.mHudTarget->IsMenuAvailable())
                    field_0x30 = 1;
            } else if (_gd.mHud->mActionMenu
                       && (_gd.mHud->mActionMenu->IsMenuActive() || _gd.mHud->mActionMenu->IsGhostDisplay()
                           || menu->IsExpandedMenuLocked())) {
                if (!mInObjectMenu && (!menu->IsExpandedMenuLocked() || mMoved)) {
                    menu->InitDirectControlData();
                    _gd.mHudTarget->CloseMenu(false);
                }
            }
            if (field_0x30) {
                mMenuObjects.RemoveAll();
                mMenuObjects.ENodeList::AddTail(objects);
                if (_gd.mHudTarget->IsMenuAvailable())
                    ExecuteActionMenu();
            }
        }
    }
    if (mPlumbBob)
        UpdatePlumbBob();
    if (mCamera && mCamera->GetMode() == 2)
        mCamera->SetMode((ESimsCam::CameraMode)1);
    field_0xa4 = 0;
}

// The pie menu for the highlighted objects, nearest to the Sim first (a bubble sort of the list).
// Not while the Sim is asleep, or still has something to do.
void InteractorModule::DirectInteractor::ExecuteActionMenu()
{
    if (!_gd.mHudTarget || !_gd.mHudTarget->IsMenuAvailable() || (mPerson && mPerson->GetIdleState() == 3)) {
        field_0x30 = 0;
        return;
    }
    if (mPerson && mPerson->CountActions(true) > 0) {
        field_0x30 = 0;
        return;
    }
    TNodeList<ISimInstance *> objects(true);
    _globals.mHouse->mObjects->GetObjectsWithCursorHighlight(8, objects);
    ObjectSlot *slot = _globals.mPlayerPerson->GetObjectSlotOutOfLine(0);
    if (slot && slot->mObjectID) {
        cXObject *carried = GetObjectModule()->GetObjectFromID(slot->mObjectID);
        ISimInstance *first = carried->GetISimInstance();
        if (first && first->HasInteractions()) {
            ISimInstance *instance = carried->GetISimInstance();
            for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
                if (objects.GetValue(node) == instance) {
                    objects.Remove(node);
                    break;
                }
            }
            objects.AddHead(carried->GetISimInstance());
        }
    }
    if (!objects.IsEmpty() && objects.Head() != objects.Tail()) {
        ISimInstance *sim = (ISimInstance *)_globals.mPlayerPerson->GetISimInstance();
        EVec3 pos;
        sim->GetPos(pos);
        int swapped;
        do {
            swapped = 0;
            NLIteratorPtrType *node = objects.Head();
            NLIteratorPtrType *next = node->mNext;
            while (node && next && node != next) {
                ISimInstance *a = (ISimInstance *)objects.GetValue(node);
                ISimInstance *b = (ISimInstance *)objects.GetValue(next);
                EVec3 posA;
                EVec3 posB;
                a->GetPos(posA);
                b->GetPos(posB);
                EVec3 offset = pos - posA;
                f32 distance = offset.MagSq();
                offset = pos - posB;
                if (offset.MagSq() < distance) {
                    ISimInstance *value = objects.GetValue(node);
                    objects.Remove(node);
                    objects.InsertAfter(next, (u32)value);
                    node = next;
                    swapped = 1;
                }
                node = node->mNext;
                if (node)
                    next = node->mNext;
            }
        } while (swapped);
    }
    if (!objects.IsEmpty()) {
        FlashPiMenu *menu = _gd.GetPlayerPiMenu();
        if (menu)
            menu->DirectControlCreateObjectMenuFromObjList(objects, true, mMoved, field_0xc8);
        field_0xc8 = 0;
    }
    ResetInputState();
}
