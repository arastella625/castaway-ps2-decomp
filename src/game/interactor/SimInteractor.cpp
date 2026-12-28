#include "game/interactor/SimInteractor.h"
#include "game/interactor/InteractorVisualizer.h"
#include "common/EGlobal.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"

// Wii: CreateResources(SimInteractor &), a resource set with the cursor's model.
inline int InteractorModule::InteractorVisualizer::CreateResources(SimInteractor &s)
{
    InteractorResourceSet *set = CreateResourceSet(s);
    if (!set)
        return 0;
    set->AddModel(0x13187659);
    return 1;
}

// Wii: GetSingleton()->GetVisualizer()->CreateResources(*this), inlined on PS2.
void InteractorModule::SimInteractor::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
}

void InteractorModule::SimInteractor::OnDestroy()
{
    InteractorManager::GetVisualizer()->DestroyResourceSet(*this);
}

// The same body as Interactor's.
void InteractorModule::SimInteractor::GetInteractorInfo(InteractorInfo &info)
{
    info.pos.x = mPos.x;
    info.pos.y = mPos.y;
    info.extents = mExtents;
}

void InteractorModule::SimInteractor::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::SimInteractor::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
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

// Wii: Interactor::ResetInputState, then the bytes at 0x31 and 0x16C. PS2 inlines the base.
void InteractorModule::SimInteractor::ResetInputState()
{
    mAxis[0] = mAxis[1] = EVec2(0.0f);
    field_0x48 = 1;
    field_0x44 = 1;
    field_0x30 = 0;
    field_0x194 = 0;
}

void InteractorModule::SimInteractor::ResetSnapTimer()
{
    mSnapTimer = ESimsCam::s_newControlParms.mSnapTime;
    mSnapped = 0;
}

// The interaction goes to the Sim it belongs to.
int InteractorModule::SimInteractor::ChooseAction(Interaction *action)
{
    if (action == 0 || action->GetPerson() == 0)
        return 0;
    return ((cXPerson *)action->GetPerson())->AddAction(action);
}

// Wii: Interactor::GetSelectionRadius (inlined on PS2), then 0 unless the field is set.
float InteractorModule::SimInteractor::GetSelectionRadius()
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

// Wii: visualizer.PreDraw(*this), inlined on PS2: the player's draw entry gets the player and
// the cursor position, then goes into the house's draw table.
void InteractorModule::SimInteractor::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.mOrderData[GetPlayerId()]->mPlayer = GetPlayerId();
    visualizer.mOrderData[GetPlayerId()]->mPos = GetPos();
    _globals.mHouse->InsertHouseObject(visualizer.mOrderData[GetPlayerId()]);
}

// The beam grows with mBeamTime from half a second on, between 0.01 and 1.
float InteractorModule::SimInteractor::GetBeamScale()
{
    return eastl::max(0.01f, eastl::min(1.0f, mBeamTime - 0.5f));
}

void InteractorModule::SimInteractor::ImmediatelyCutCursorAndCameraToPos(const EVec3 &pos)
{
    field_0x198 = 1;
    mPos = pos;
    mCamera->ForceTarget(pos);
}

// Releasing a direction stops that axis; releasing 0x12 closes the Sim switcher. The Wii
// build also clears two more axes for commands 0x1D and 0x1E, which PS2 does not have.
void InteractorModule::SimInteractor::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
    if (command == 0) {
        field_0x30 = 0;
        if (mActive == 2)
            mActive = 1;
        ResetSnapTimer();
    } else if (command == 1) {
        field_0x194 = 0;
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

// Holding command 0x12 opens the HUD's Sim switcher once. The Wii build also skips it in
// social mode, which PS2 does not have here.
void InteractorModule::SimInteractor::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    if (mSimSwitcherOpen && command == 0x14)
        return;
    if (!_globals.mPlayerPerson)
        return;
    if (command != 0x12)
        return;
    if (mRepeatDelay >= 10)
        return;
    mRepeatDelay = 10;
    if (mSimSwitcherOpen)
        return;
    if (!_globals.mPlayerPerson)
        return;
    if (!_gd.mHud)
        return;
    mSimSwitcherOpen = 1;
    _gd.mHud->ActivateSimSwitcher();
}

// Marks the player's cursor as stopped in _globals' per-player bytes at +0x170 (the Wii
// stores the same byte), closes the input session and sets the plumb-bob's motion state.
void InteractorModule::SimInteractor::OnStop()
{
    _globals.field_0x170[mPlayer] = 1;
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
    mPlumbBob = PlumbBob::GetPlumbob();
    if (mPlumbBob)
        mPlumbBob->SetState(3);
}

// Wii: EVec3::Set(float).
static inline void SetAll(EVec3 &v, f32 value)
{
    v.x = v.y = v.z = value;
}

// Keeps the centre of the nearest object the cursor overlaps, on top of its box. Null starts
// a new search from the cursor.
extern const f32 kSimOverlapFar; // 0x4B0630
void InteractorModule::SimInteractor::UpdateOverlapIntersection(OverlapData *data)
{
    if (data) {
        EVec3 center = data->mBound->Center();
        center.z = data->mBound->mMax.z;
        EVec3 diff(center.x - mPos.x, center.y - mPos.y, 0.0f);
        f32 distSq = diff.x * diff.x + diff.y * diff.y;
        if (distSq < mOverlapDistSq) {
            mOverlapBound = *data->mBound;
            mOverlapPos = center;
            mOverlapDistSq = distSq;
            mOverlapObject = data->mObject;
        }
    } else {
        mLastOverlapPos = mOverlapPos;
        SetAll(mOverlapBound.mMin, 0.0f);
        SetAll(mOverlapBound.mMax, 0.0f);
        mOverlapPos = mPos;
        mOverlapPos.z = 0.0f;
        mOverlapDistSq = kSimOverlapFar;
    }
}

void FadeSquare::StopDraw()
{
    StopDrawInline();
}

bool FadeSquare::ShouldDraw()
{
    return mFade > 0.0f;
}

bool InteractorModule::SimInteractor::IsSimulatorPaused()
{
    return GetSimulator()->GetSpeedMultiplier() == 0.0f;
}

void InteractorModule::SimInteractor::SetupCamera()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (camera)
        camera->SetMode((ESimsCam::CameraMode)0);
}

InteractorModule::SimInteractor::~SimInteractor()
{
    if (mSimSwitcherOpen && _gd.mHud)
        _gd.mHud->DeactivateSimSwitcher();
}

void InteractorModule::SimInteractor::OnStart(const InteractorParams *params)
{
    const InteractorInputManager::ButtonSemantic buttons[] = {
        {5, (InteractorInputManager::InteractorCommand)0},
        {0x39, (InteractorInputManager::InteractorCommand)0x14},
        {0xd, (InteractorInputManager::InteractorCommand)0x12},
    };
    const InteractorInputManager::StickSemantic sticks[] = {
        {0, 0, (InteractorInputManager::InteractorCommand)7},
        {0, 1, (InteractorInputManager::InteractorCommand)8},
        {1, 0, (InteractorInputManager::InteractorCommand)0xf},
        {1, 1, (InteractorInputManager::InteractorCommand)0x10},
    };
    mPlayer = params->mPlayer;
    InteractorManager::GetInputManager()->OpenSessionInline(mPlayer, this, 3, buttons, 4, sticks,
                                                            "SimInteractor", 100);
    SetupCamera();
    mPos = s_invalidPos;
    ResetInputState();
    mPlumbBob = PlumbBob::GetPlumbob();
    mCamera = 0;
    field_0x224 = EVec3(0.0f);
    field_0x194 = 0;
    mSnapped = 0;
    field_0x1a0 = 0;
    mOverlapObject = 0;
    field_0x234 = 0;
    mActive = 0;
    for (int i = 0; i < 10; i++)
        mSquares[i].StopDrawInline();
    field_0x188 = 0;
    mBeamTime = 0.0f;
}

// Last in the file so that zeros follow its float in .rodata, as in the game: the rebuild
// compares a literal up to the first zero byte.
InteractorModule::SimInteractor::SimInteractor()
    : field_0x188(0), mBeamTime(0.0f), mSnapTimer(0.0f), field_0x194(0), field_0x198(0), field_0x19c(0xffffffff),
      mPlumbBob(0), mOverlapPos(0.0f), mOverlapDistSq(3.4e38f), mLastOverlapPos(0.0f), field_0x210(0.0f),
      mOverlapObject(0), field_0x234(0), mSimSwitcherOpen(0), mRepeatDelay(0)
{
}
