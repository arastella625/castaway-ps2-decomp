#include "game/interactor/RayInteractor.h"

#include "common/EGlobal.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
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
    info.x = mPos.x;
    info.y = mPos.y;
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

#ifdef NON_MATCHING
// 22 of 36 words differ, as RayManipulator's: two nops before div.s, and f12 for the product.
void InteractorModule::RayInteractor::CalculateCameraRotationPoint()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera) {
        f32 radius = 1.0f / (camera->GetCurZoomRatio() + 1.0f) * m_sMinimumCameraTurnRadius;
        mCameraRotationPoint = GetPositionAlongCamZ(radius + radius);
        ClampPosToLot(mCameraRotationPoint, 0);
    }
}
#endif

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
