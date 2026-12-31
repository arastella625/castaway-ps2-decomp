// The game calls CTilePt's out-of-line copies here.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/RayInteractor.h"

#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/EHouse.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/PersonPosition.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/cXPerson.h"

InteractorModule::RayInteractor::~RayInteractor()
{
    if (mSimSwitcherOpen && _gd.mHud)
        _gd.mHud->DeactivateSimSwitcher();
    m_SingletonRayInteractor = 0;
}

// Wii: CreateResources(RayInteractor &), inlined on PS2.
inline int InteractorModule::InteractorVisualizer::CreateResources(RayInteractor &r)
{
    InteractorResourceSet *set = CreateResourceSet(r);
    if (!set)
        return 0;
    set->AddModel(0x13187659);
    return 1;
}

// Player 0 takes the controller (four buttons and both sticks), the camera is set up, the cursor
// starts nowhere, and the classic-control tutorial is offered.
void InteractorModule::RayInteractor::OnStart(const InteractorParams *params)
{
    const InteractorInputManager::ButtonSemantic buttons[] = {
        {5, (InteractorInputManager::InteractorCommand)0},
        {9, (InteractorInputManager::InteractorCommand)2},
        {0x39, (InteractorInputManager::InteractorCommand)0x14},
        {0xd, (InteractorInputManager::InteractorCommand)0x12},
    };
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)7},
        {0, 1, (InteractorInputManager::InteractorCommand)8},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    mPlayer = 0;
    InteractorManager::GetInputManager()->OpenSessionInline(mPlayer, this, 4, buttons, 4, sticks,
                                                            "RayInteractor", 100);
    SetupCamera();
    mPos = s_invalidPos;
    ResetInputState();
    mPlumbBob = PlumbBob::GetPlumbob();
    mCamera = 0;
    field_0xc4 = EVec3(0.0f);
    field_0x78 = 0;
    mSnapped = 0;
    field_0x84 = 0;
    mActive = 0;
    field_0x70 = 0.0f;
    CURTarget::Instance()->AddVisibilityRef(field_0x64, "RayInteractor::OnStart");
    SetBaseCursorState(0);
    CURTarget::Instance()->SetCursorHighlight(false);
    m_SingletonRayInteractor = this;
    field_0x114 = 0;
    field_0xf0 = 0;
    mMovingToSim = 0;
    field_0xe8 = 0;
    ResetCursor();
    if (_gd.mHud)
        _gd.mHud->TryCreateTutorialDialog((UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex)0x21,
                                          "intro_classic_control_title", "intro_classic_control", true, true, 0);
}

// Ends the player's input session, puts the plumb bob to rest and empties the picking lists.
void InteractorModule::RayInteractor::OnStop()
{
    _globals.field_0x170[mPlayer] = 1;
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
    mPlumbBob = PlumbBob::GetPlumbob();
    if (mPlumbBob)
        mPlumbBob->SetState(3);
    field_0xe4 = -1.0f;
    CURTarget::Instance()->DelVisibilityRef(field_0x64, "RayInteractor::OnStop");
    m_SingletonRayInteractor = 0;
    field_0xf4.clear();
    field_0x104.clear();
    field_0x118.clear();
    field_0x114 = 0;
    field_0xf0 = 0;
}

void InteractorModule::RayInteractor::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
}

void InteractorModule::RayInteractor::OnDestroy()
{
    InteractorManager::GetVisualizer()->DestroyResourceSet(*this);
}

// Nothing while the cursor is off the lot.
void InteractorModule::RayInteractor::GetInteractorInfo(InteractorInfo &info)
{
    if (mPos.x < 0.0f || mPos.y < 0.0f)
        return;
    info.pos.x = mPos.x;
    info.pos.y = mPos.y;
    info.extents = mExtents;
}

void InteractorModule::RayInteractor::UpdateObjectHighlights(EIObjectMan *man)
{
    RaySceneObjectsIntersectTest(man);
}

// Wii: visualizer.PreDraw(*this), inlined on PS2.
void InteractorModule::RayInteractor::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.mOrderData[GetPlayerId()]->mPlayer = GetPlayerId();
    visualizer.mOrderData[GetPlayerId()]->mPos = GetPos();
    _globals.mHouse->InsertHouseObject(visualizer.mOrderData[GetPlayerId()]);
}

// Wii: visualizer.Draw(*this), inlined on PS2: the plumb bob over the selected Sim.
void InteractorModule::RayInteractor::Draw(InteractorVisualizer &visualizer)
{
    PlumbBob *bob = PlumbBob::GetPlumbob();
    cXPerson *person = _globals.GetSelectedPerson();
    if (bob) {
        bob->SetPlayerColor();
        if (person && person->IsInWorldOutOfLine() && person->mVars[0x22] == 0
            && !_globals.mCameraDirector->IsInSocialModePlayerControlledCameraMode())
            bob->Draw(InteractorVisualizer::s_pERC);
    }
}

// CameraDirector::IsInControl, with the branch the caller below needs: the header's version
// compiles to a sltu where the game has a movz of zero.
inline bool IsDirectorInControl(const CameraDirector *director)
{
    bool inControl = false;
    if (director->mState && director->mState != 8)
        inControl = true;
    return inControl;
}

// Holding command 0x12 opens the HUD's Sim switcher once, taking the camera back from the
// director first.
void InteractorModule::RayInteractor::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    if (mSimSwitcherOpen && command == 0x14)
        return;
    if (command != 0x12)
        return;
    if (mRepeatDelay >= 10)
        return;
    mRepeatDelay = 10;
    bool released = true;
    if (_globals.mCameraDirector && IsDirectorInControl(_globals.mCameraDirector)) {
        if (_globals.mCameraDirector->mMode)
            _globals.mCameraDirector->ReleaseCurrentCamera();
        else
            released = false;
    }
    if (!released)
        return;
    if (mSimSwitcherOpen)
        return;
    if (!_globals.mPlayerPerson)
        return;
    if (_gd.mG2DShown)
        return;
    if (!_gd.mHud)
        return;
    mSimSwitcherOpen = 1;
    _gd.mHud->ActivateSimSwitcher();
}

void InteractorModule::RayInteractor::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
    if (command == 0) {
        field_0x30 = 0;
        if (mActive == 2)
            mActive = 1;
        ResetSnapTimer();
    } else if (command == 1) {
    } else if (command == 2) {
        field_0xe8 = 0;
    } else if (command == 7) {
        mAxis[0].x = 0.0f;
    } else if (command == 8) {
        mAxis[0].y = 0.0f;
    } else if (command == 15) {
        mAxis[1].x = 0.0f;
    } else if (command == 16) {
        mAxis[1].y = 0.0f;
    } else if (command == 0x12) {
        if (mSimSwitcherOpen && _gd.mHud) {
            mSimSwitcherOpen = 0;
            mRepeatDelay = 0;
            _gd.mHud->DeactivateSimSwitcher();
        }
    }
}

void InteractorModule::RayInteractor::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    if (command == 7)
        mAxis[0].x = value;
    else if (command == 8)
        mAxis[0].y = value;
    else if (command == 15)
        mAxis[1].x = value;
    else if (command == 16)
        mAxis[1].y = value;
}

void InteractorModule::RayInteractor::ResetInputState()
{
    mAxis[0] = mAxis[1] = EVec2(0.0f);
    field_0x48 = 1;
    field_0x44 = 1;
    field_0x30 = 0;
    field_0x78 = 0;
    mTracker.ResetInline();
}

// The middle of the screen.
void InteractorModule::RayInteractor::ResetCursor()
{
    mTracker.SetCursorInline((int)(m_ScreenWidth * 0.5f), (int)(m_ScreenHeight * 0.5f));
    mMovingToSim = 0;
    mTracker.ResetInline();
}

void InteractorModule::RayInteractor::ResetSnapTimer()
{
    mSnapTimer = ESimsCam::s_newControlParms.mSnapTime;
    mSnapped = 0;
}

float InteractorModule::RayInteractor::GetSelectionRadius()
{
    float radius;
    ESimsCam *cam = CameraManager::GetSingleton()->GetCamera();
    if (cam)
        radius = BlendFloat(cam->GetCurZoomRatio(), 0.35f, 1.0f);
    else
        radius = 0.0f;
    if (mActive == 0)
        radius = 0.0f;
    return radius;
}

int InteractorModule::RayInteractor::IsSimulatorPaused()
{
    return GetSimulator()->GetSpeedMultiplier() == 0.0f;
}

void InteractorModule::RayInteractor::SetupCamera()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera)
        camera->SetMode((ESimsCam::CameraMode)2);
}

int InteractorModule::RayInteractor::ChooseAction(Interaction *action)
{
    if (action == 0 || action->GetPerson() == 0)
        return 0;
    return ((cXPerson *)action->GetPerson())->AddAction(action);
}

int InteractorModule::RayInteractor::UpdateInteractorOnFloorPosition()
{
    mPos = mFloorPos;
    mPos.z = 0.0f;
    return 1;
}

void InteractorModule::RayInteractor::MoveToNewSim(const EVec3 &pos)
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera) {
        EVec3 target(pos.x, pos.y, pos.z);
        ClampPosToLot(target, 0);
        camera->SetTarget(target);
        mMovingToSim = 1;
    }
}

f32 InteractorModule::RayInteractor::GetCameraSpeedScaledByZoom()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    return m_CameraSpeedScaleFactor * ((camera->GetCurZoomRatio() + 1.0f) * 0.5f);
}

void InteractorModule::RayInteractor::CalculateCameraRotationPoint()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera) {
        f32 radius = camera->GetCurZoomRatio() + 1.0f;
        radius = 1.0f / radius;
        radius = radius * m_sMinimumCameraTurnRadius;
        mCameraRotationPoint = GetPositionAlongCamZ(radius + radius);
        ClampPosToLot(mCameraRotationPoint, 0);
    }
}

// Keeps a position inside the lot by a fraction of its size.
void InteractorModule::RayInteractor::ClampPosToLot(EVec3 &pos, f32 *scale)
{
    f32 ySize = (f32)gFixedWorld->GetYSize() - 1.0f;
    f32 xSize = (f32)gFixedWorld->GetXSize() - 1.0f;
    f32 margin = scale ? *scale : m_LotScaleFactor;
    f32 yMargin = margin * ySize;
    f32 xMargin = margin * xSize;
    f32 yMax = ySize - yMargin;
    f32 yMin = yMargin + 1.0f;
    f32 xMax = xSize - xMargin;
    f32 xMin = xMargin + 1.0f;
    Component(pos, 0) = Component(pos, 0) >= yMin ? (Component(pos, 0) <= yMax ? Component(pos, 0) : yMax) : yMin;
    Component(pos, 1) = Component(pos, 1) >= xMin ? (Component(pos, 1) <= xMax ? Component(pos, 1) : xMax) : xMin;
}

// A point a distance along the camera's line of sight on the ground plane, from the camera's
// ground position. The sum's height is always 0.
EVec3 InteractorModule::RayInteractor::GetPositionAlongCamZ(f32 distance)
{
    CameraWindow *window = (CameraWindow *)_globals.GetWin();
    if (!window)
        return EVec3(0.0f, 0.0f, 0.0f);
    const EVec3 &camera = window->mCameraPos;
    EVec3 position;
    position.x = camera.x;
    position.y = camera.y;
    position.z = camera.z;
    EMat4 matrix;
    CopyMat4(&matrix, window->mCameraMat);
    EVec3 direction;
    direction = *(EVec3 *)matrix.m[2];
    direction = EVec3(-direction.x, -direction.y, -direction.z);
    direction.z = 0.0f;
    EVec3 result(position.x, position.y, position.z);
    result += EVec3(direction.x * distance, direction.y * distance, direction.z);
    result.z = 0.0f;
    return EVec3(result.x, result.y, result.z);
}

// Pans the camera's target by the cursor's leftover movement, along the camera's own right and
// backward directions on the ground.
void InteractorModule::RayInteractor::UpdateCameraPosition()
{
    CameraWindow *window = (CameraWindow *)_globals.GetWin();
    if (!window)
        return;
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (!camera)
        return;
    f32 step = m_sCameraPanningSpeed * _dt;
    f32 right = mCursorMove.x * step;
    f32 back = mCursorMove.y * step;
    EMat4 matrix;
    CopyMat4(&matrix, window->mCameraMat);
    EVec3 xAxis;
    EVec3 zAxis;
    xAxis = *(EVec3 *)matrix.m[0];
    zAxis = *(EVec3 *)matrix.m[2];
    back = -back;
    f32 speed = GetCameraSpeedScaledByZoom();
    EVec3 xMove;
    xMove = xAxis * (speed * right);
    xMove.z = 0.0f;
    EVec3 zMove;
    zMove = zAxis * (speed * back);
    zMove.z = 0.0f;
    EVec3 move(xMove.x + zMove.x, xMove.y + zMove.y, xMove.z);
    EVec3 target(*mCamera->GetTarget());
    target += move;
    ClampPosToLot(target, 0);
    if (field_0x44 != 1 || field_0x48)
        camera->SetTarget(target);
}

// IsCameraDirectorInControl's body, inlined here.
inline bool IsCameraDirectorInControlInline()
{
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl())
        return true;
    return false;
}

// Wii: ParseControls, inlined on PS2: which sticks are centred.
inline void InteractorModule::RayInteractor::ParseControls()
{
    field_0x44 = field_0x48 = 0;
    if (CallFabsf(mAxis[0].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[0].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x44 = 1;
    if (CallFabsf(mAxis[1].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[1].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x48 = 1;
    if (!field_0x44)
        field_0x78 = 0;
}

// The switcher closes without a Sim, when the pause menu is up, or when its delay runs out.
// The Wii has it inline too; the name is ours.
inline bool InteractorModule::RayInteractor::ShouldCloseSimSwitcher()
{
    bool close = false;
    if (!_globals.mPlayerPerson || _gd.mG2DShown) {
        close = true;
    } else if (mRepeatDelay > 0) {
        mRepeatDelay--;
        if (mRepeatDelay == 0)
            close = true;
    }
    return close;
}

// FixedWorld.h's returns an int, and Update's test needs the xor that inverting a bool leaves.
static inline bool IsOutOfBounds(const cFixedWorld *world, const CTilePt &tile)
{
    return world->OutOfBounds(tile);
}

// One frame of the live-mode cursor: the sticks move the screen cursor and the camera, the floor
// point under it is found, and the plumb bob follows the selected Sim or opens the action menu.
void InteractorModule::RayInteractor::Update(float seconds)
{
    if (InteractorManager::GetSingletonInline()->GetPlayerInteractorInline(0, 0))
        return;
    if (mMovingToSim)
        ResetCursor();
    CastRay();
    CalculateCameraRotationPoint();
    Interactor::Update(seconds);
    ParseControls();
    if (mSimSwitcherOpen)
        field_0xe8 = 0;
    if (IsSimulatorPaused())
        field_0xe8 = 0;
    {
        EVec2 offset(0.0f);
        mTracker.UpdateInline(mAxis[0], mCursor, mCursorMove, field_0xe8);
    }
    if (field_0xe8)
        CURTarget::Instance()->SetCursorState(0xb);
    else
        CURTarget::Instance()->SetCursorState(mBaseCursorState);
    UpdateCameraPosition();
    UpdateInteractorOnFloorPosition();
    if (field_0x70 < 1000.0f)
        field_0x70 += _dt;
    EVec3 pos;
    if (mSimSwitcherOpen && _gd.mHud) {
        cXPerson *chosen = _gd.mHud->GetSimSwitcherPlayer();
        if (chosen && chosen != _globals.mPlayerPerson) {
            _globals.SetSelectedPerson(chosen);
            if (_globals.mPlayerPerson) {
                FTilePt &location = _globals.mPlayerPerson->GetLocationRef();
                EVec3 target;
                target.x = location.mY * 0.0625f;
                target.y = location.mX * 0.0625f;
                target.z = 0.0f;
                MoveToNewSim(target);
            }
        }
        if (mSimSwitcherOpen && ShouldCloseSimSwitcher()) {
            mRepeatDelay = 0;
            mSimSwitcherOpen = 0;
            _gd.mHud->DeactivateSimSwitcher();
        }
    }
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    GetPersonPositionInline(&pos, person, false, true);
    FTilePt tile((int)pos.y, (int)pos.x);
    tile.CenterOnTile();
    if (!field_0x84) {
        bool inside = !IsOutOfBounds(GetFixedWorld(), CTilePt(tile, 0));
        if (inside && mPlumbBob) {
            field_0x84 = 1;
            if (mPos == s_invalidPos) {
                mPos = pos;
                mPos.z = 0.0f;
            }
        }
    }
    if (mPos == s_invalidPos) {
        mPos.x = mPos.y = 1.0f;
        mPos.z = 0.0f;
    }
    if (mPlumbBob)
        mPlumbBob->ClearFrameUpdateCount();
    if (mCamera && !IsCameraDirectorInControlInline()) {
        if (mSnapPending) {
            mSnapPending = 0;
            mPos = mSnapPos;
        } else {
            switch (mActive) {
            case 0:
                mActive = 1;
                break;
            case 1: {
                EVec2 offset(pos.x, pos.y);
                offset -= EVec2(mPos.x, mPos.y);
                mPlumbBob->SetState(3);
                mPlumbBob->SetTargetPos(&pos);
                if (field_0x30 && _gd.mHud && _gd.mHud->IsActionMenuFlashReady()) {
                    mActive = 2;
                    ExecuteActionMenu();
                    field_0x30 = 0;
                }
                break;
            }
            case 2:
                if (!field_0x44)
                    mActive = 1;
                break;
            }
        }
        if (field_0x78) {
            mSnapTimer = 0.0f;
            MoveToNewSim(pos);
        }
    }
    if (IsCameraDirectorInControlInline() && mPlumbBob)
        ReturnPlumbobToSim(mPlumbBob, pos);
    if (mPlumbBob) {
        mPlumbBob->Update(mPlayer);
        mPlumbBob->GetExtents(mExtents);
        if (mPlumbBob->GetParticleVisibility())
            IsSimulatorPaused();
        else
            IsSimulatorPaused();
    }
}

// The pie menu for everything under the cursor. What the Sim carries goes to the head of the list.
void InteractorModule::RayInteractor::ExecuteActionMenu()
{
    if (!_gd.mHudTarget || !_gd.mHudTarget->IsMenuAvailable()) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        field_0x30 = 0;
        return;
    }
    TNodeList<ISimInstance *> objects(true);
    _globals.mHouse->mObjects->GetObjectsWithCursorHighlight(1, objects);
    if (objects.Head() && _globals.mPlayerPerson) {
        ObjectSlot *slot = _globals.mPlayerPerson->GetObjectSlotOutOfLine(0);
        if (slot && slot->mObjectID) {
            cXObject *carried = GetObjectModule()->GetObjectFromID(slot->mObjectID);
            ISimInstance *instance = carried->GetISimInstance();
            NLIteratorPtrType *node = objects.Head();
            if (node) do {
                if (objects.GetValue(node) == instance) {
                    objects.Remove(node);
                    objects.AddHead(carried->GetISimInstance());
                    break;
                }
                node = node->mNext;
            } while (node);
        }
    }
    FlashPiMenu *menu = _gd.GetPlayerPiMenu();
    if (menu && menu->CreateObjectMenuFromObjList(objects))
        UIAUDIO::Instance()->PlaySound(0x374BDCEA);
    ResetInputState();
}

// Wii: CurrentHitPointisValid, inlined on PS2.
inline bool InteractorModule::RayInteractor::CurrentHitPointisValid() const
{
    if (!CURTarget::Instance()->GetCursorHighlight() && !CURTarget::Instance()->mCursorState)
        return false;
    return mFloorPos.z >= 0.0f;
}

// Command 0 asks for the pie menu, 0x14 changes to the social or the direct interactor and stops
// what the Sim does, 0x12 opens the Sim switcher and 4 drops the last action queued.
void InteractorModule::RayInteractor::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    if (mSimSwitcherOpen && command == 0x14)
        return;
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    if (command == 0 && (!person->IsPet() || _globals.mEnablePlayerSelectablePets)) {
        if (CurrentHitPointisValid() || field_0xf0 == 1)
            field_0x30 = 1;
    } else if (command == 1) {
        field_0x78 = 1;
    } else if (command == 2) {
        field_0xe8 = 1;
    } else if (command == 0x14) {
        if (!_gd.field_0x64) {
            InteractorParams params;
            if (_globals.mEnableAllInteractors)
                params.field_0x0 = 2;
            else
                params.field_0x0 = 0;
            params.mPlayer = mPlayer;
            params.mCallback = 0;
            params.mUserData = 0;
            InteractorManager::GetSingletonInline()->ChangeActiveInteractorInline(&params);
            if (_gd.mHudTarget)
                _gd.mHudTarget->CloseMenu(false);
            if (!_globals.mEnableAllInteractors && person && (!person->IsPet() || _globals.mEnablePlayerSelectablePets)) {
                if (person->IsSleeping())
                    person->CancelAllButLastActions();
                else
                    person->CancelAllActions();
            }
        }
    } else if (command == 0x12) {
        bool free = true;
        CameraDirector *director = _globals.mCameraDirector;
        if (director && IsDirectorInControl(director)) {
            if (director->mMode)
                director->ReleaseCurrentCamera();
            else
                free = false;
        }
        if (free && _gd.mHud && !_gd.mG2DShown && !mSimSwitcherOpen) {
            mSimSwitcherOpen = 1;
            mRepeatDelay = 0x1e;
            _gd.mHud->ActivateSimSwitcher();
        }
    } else if (command == 4) {
        if (!UISimulatorSupport::SelectedSimIsPet() || _globals.mEnablePlayerSelectablePets)
            person->CancelLastAction();
    }
}

// Wii: ReturnPlumbobToSim, which only turns the cursor off here.
void InteractorModule::RayInteractor::ReturnPlumbobToSim(PlumbBob *bob, EVec3 &pos)
{
    mActive = 0;
}

// Where the cursor's ray leaves the lot's box. A point more than two metres up is on no floor.
void InteractorModule::RayInteractor::CastRay()
{
    EVec2 screen(mCursor.x / m_ScreenWidth, mCursor.y / m_ScreenHeight);
    EVec3 direction;
    _globals.TransformToWorld(screen, direction);
    field_0x128 = direction;
    E3DWindow *window = _globals.GetWin();
    if (window) {
        EVec3 eye(window->mPosition);
        EVec3 hit;
        f32 distance = 1000.0f;
        f32 height = (f32)gFixedWorld->GetYSize() - 1.0f;
        f32 width = (f32)gFixedWorld->GetXSize() - 1.0f;
        EBound3 box(0.0f);
        box.mMin = EVec3(0.0f, 0.0f, 0.0f);
        box.mMax = EVec3(height, width, height);
        RayPicker::IntersectRayAABB(eye, direction, box, distance, hit);
        if (hit.z > 2.0f)
            mOnGround = 0;
        else
            mOnGround = 1;
        hit.z = 0.05f;
        mFloorPos = hit;
    }
}
