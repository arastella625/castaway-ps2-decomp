// The game calls CTilePt's out-of-line copies here.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/SimInteractor.h"
#include "engine/resource/ERModel.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ELights.h"
#include "common/EVec3Length.h"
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
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/PersonPosition.h"
#include "game/level/EBaseInstance.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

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

// Wii: ERC::ModelMatrix, inlined on PS2.
static inline void ModelMatrix(ERC *rc, const EMat4 *matrix)
{
    rc->ModelMatrices(matrix, 1);
}

// A square of light on the floor where the cursor was; it grows as it fades.
void FadeSquare::Draw(ERC *rc, EVec3 &color)
{
    if (!mModel)
        return;
    ELights lights;
    lights.mNumDirectional = 1;
    lights.mNumPoints = 0;
    ESimsCam *camera = _globals.GetCam();
    lights.mDirectional[0].mDirection = camera->mTarget - camera->mEye;
    f32 y = lights.mDirectional[0].mDirection.y;
    lights.mDirectional[0].mDirection.y = lights.mDirectional[0].mDirection.x;
    lights.mDirectional[0].mDirection.x = -y;
    Normalize(lights.mDirectional[0].mDirection);
    lights.mDirectional[0].mColor = color;
    lights.mAmbient = color * PlumbBob::s_plumbBobParms.mAmbient;
    EMat4 mat;
    mat.Id();
    mat.PostTranslate(mPos);
    if (mGrowing)
        mat.PreScale(mModel->mScale * (mFade * 4.0f + 1.0f));
    else
        mat.PreScale(mModel->mScale * (mFade + 0.5f));
    rc->Lights(&lights);
    ModelMatrix(rc, &mat);
    if (mGrowing)
        rc->SetAlpha(0.5f - mFade);
    else
        rc->SetAlpha(mFade);
    mModel->Draw(rc);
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

// IsCameraDirectorInControl's body, inlined here.
inline bool IsCameraDirectorInControlInline()
{
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl())
        return true;
    return false;
}

// Wii: ParseControls, inlined on PS2: which sticks are centred.
inline void InteractorModule::SimInteractor::ParseControls()
{
    field_0x44 = field_0x48 = 0;
    if (CallFabsf(mAxis[0].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[0].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x44 = 1;
    if (CallFabsf(mAxis[1].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[1].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x48 = 1;
}

// The switcher closes without a Sim, or when its delay runs out.
inline bool InteractorModule::SimInteractor::ShouldCloseSimSwitcher()
{
    bool close = false;
    if (!_globals.mPlayerPerson) {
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

// IsPosOutsideWorld's body (InteractorUtils.cpp), with its swapped axes.
static inline int IsPosOutsideWorldInline(const EVec3 &pos)
{
    f32 height = GetFixedWorld()->GetYSize() - 1.0f;
    f32 width = GetFixedWorld()->GetXSize() - 1.0f;
    if (pos.x < 1.0f || pos.x > height)
        return 1;
    if (pos.y < 1.0f || pos.y > width)
        return 1;
    return 0;
}

// Wii: ReturnPlumbobToSim, which only turns the cursor off here.
void InteractorModule::SimInteractor::ReturnPlumbobToSim(PlumbBob *bob, EVec3 &pos)
{
    mActive = 0;
}

// One frame of the live-mode cursor: it walks the ground with the left stick, lights the tile it
// is on, and the plumb bob stays over the selected Sim.
void InteractorModule::SimInteractor::Update(float seconds)
{
    Interactor::Update(seconds);
    ParseControls();
    if (mBeamTime < 1000.0f)
        mBeamTime += _dt;
    EVec3 pos;
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    GetPersonPositionInline(&pos, person, false, true);
    FTilePt tile((int)pos.y, (int)pos.x);
    tile.CenterOnTile();
    if (!field_0x1a0 && !IsOutOfBounds(GetFixedWorld(), CTilePt(tile, 0))) {
        if (mPlumbBob) {
            field_0x1a0 = 1;
            if (mPos == s_invalidPos) {
                mPos = pos;
                mPos.z = 0.0f;
                EVec3 square((int)mPos.x + 0.5f, (int)mPos.y + 0.5f, 0.05f);
                mSquares[field_0x188].StartDraw(square, true);
                mSquares[field_0x188].StartFade();
            }
        }
    }
    if (mPos == s_invalidPos) {
        mPos.x = mPos.y = 1.0f;
        mPos.z = 0.0f;
        EVec3 square((int)mPos.x + 0.5f, (int)mPos.y + 0.5f, 0.05f);
        mSquares[field_0x188].StartDraw(square, true);
        mSquares[field_0x188].StartFade();
    }
    if (mPlumbBob)
        mPlumbBob->ClearFrameUpdateCount();
    for (int i = 0; i < 10; i++)
        mSquares[i].Update(_dt);
    if (mCamera && !IsCameraDirectorInControlInline()) {
        if (mSnapPending) {
            mSnapPending = 0;
            mPos = mSnapPos;
        } else {
            if (!field_0x44) {
                EVec3 next(mPos);
                MoveCursorAlongCameraTargetVector(next, mAxis[0], mCamera, mCamera->GetCursorSpeed());
                if (IsPosOutsideWorldInline(next)) {
                    mAxis[0].x = 0.0f;
                    mAxis[0].y = 0.0f;
                } else {
                    mPos = next;
                }
            }
            switch (mActive) {
            case 0:
                mActive = 1;
                break;
            case 1: {
                EVec2 offset(pos.x, pos.y);
                offset -= EVec2(mPos.x, mPos.y);
                if (offset.x * offset.x + offset.y * offset.y <= 0.0625f)
                    mOverlapPos.z = pos.z;
                mPos.z += (mOverlapPos.z - mPos.z) * ESimsCam::s_newControlParms.mCursorHeightRate;
                mPlumbBob->SetState(3);
                mPlumbBob->SetTargetPos(&pos);
                if ((int)mLastPos.x != (int)mPos.x || (int)mLastPos.y != (int)mPos.y) {
                    mSquares[field_0x188].StartFade();
                    EVec3 square((int)mPos.x + 0.5f, (int)mPos.y + 0.5f, 0.05f);
                    for (int i = 0; i < 10; i++) {
                        if (mSquares[i].GetPos() == square)
                            mSquares[i].StopDrawInline();
                    }
                    field_0x188 = (field_0x188 + 1) % 10;
                    mSquares[field_0x188].StartDraw(square, false);
                }
                if (field_0x30) {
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
        if (field_0x194) {
            mSnapTimer = 0.0f;
            field_0x194 = 0;
            ImmediatelyCutCursorAndCameraToPos(pos);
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
                SnapToPos(target);
            }
        }
        if (mSimSwitcherOpen && ShouldCloseSimSwitcher()) {
            mRepeatDelay = 0;
            mSimSwitcherOpen = 0;
            _gd.mHud->DeactivateSimSwitcher();
        }
    }
}

// The pie menu for everything under the cursor. What the Sim carries goes to the head of the list.
void InteractorModule::SimInteractor::ExecuteActionMenu()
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

// CameraDirector::IsInControl, with the branch the caller below needs: the header's version
// compiles to a sltu where the game has a movz of zero.
inline bool IsDirectorInControl(const CameraDirector *director)
{
    bool inControl = false;
    if (director->mState && director->mState != 8)
        inControl = true;
    return inControl;
}

// Command 0 asks for the pie menu, 1 cuts back to the Sim, 0x14 changes to the direct interactor
// and stops what the Sim does, 0x12 opens the Sim switcher and 4 drops the last action queued.
// The next-Sim branch under 0x12 can't be reached; it is in the Wii build too.
void InteractorModule::SimInteractor::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
    cXPerson *person = _globals.mPlayerPerson;
    if (!person)
        return;
    if (command == 0 && (!person->IsPet() || _globals.mEnablePlayerSelectablePets)) {
        field_0x30 = 1;
    } else if (command == 1) {
        field_0x194 = 1;
    } else if (command == 0x14) {
        if (!_gd.field_0x64) {
            InteractorParams params;
            params.field_0x0 = 0;
            params.mPlayer = mPlayer;
            params.mCallback = 0;
            params.mUserData = 0;
            InteractorManager::GetSingletonInline()->ChangeActiveInteractorInline(&params);
            if (_gd.mHudTarget)
                _gd.mHudTarget->CloseMenu(false);
            if (person && !person->IsPet()) {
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
        if (free && _gd.mHud && !mSimSwitcherOpen) {
            if (command == 0x12) {
                mSimSwitcherOpen = 1;
                mRepeatDelay = 0x1e;
                _gd.mHud->ActivateSimSwitcher();
            } else {
                _globals.AdvanceSelectedPerson();
                person = _globals.mPlayerPerson;
                if (person) {
                    FTilePt &location = person->GetLocationRef();
                    EVec3 target;
                    target.x = location.mY * 0.0625f;
                    target.y = location.mX * 0.0625f;
                    target.z = 0.0f;
                    SnapToPos(target);
                }
            }
        }
    } else if (command == 4) {
        if (!UISimulatorSupport::SelectedSimIsPet() || _globals.mEnablePlayerSelectablePets)
            person->CancelLastAction();
    }
}

// Lights what a tall box around the cursor overlaps and offers interactions, or only the object
// the open menu is for.
void InteractorModule::SimInteractor::UpdateObjectHighlights(EIObjectMan *man)
{
    cXObject *selected = 0;
    if (_gd.mHud && _gd.mHud->mActionMenu)
        selected = _gd.mHud->mActionMenu->GetSelectedObject();
    if (selected) {
        man->TurnOffAllHighlights(0);
        ISimInstance *instance = (ISimInstance *)selected->GetISimInstance();
        if (instance)
            instance->SetHighlight(1, true);
    } else {
        TNodeList<ISimInstance *> instances(true);
        man->GetObjects(instances);
        for (NLIteratorPtrType *it = instances.Head(); it; it = it->mNext) {
            ISimInstance *instance = (ISimInstance *)instances.GetValue(it);
            EBound3 area(0.0f);
            f32 radius = GetSelectionRadius();
            area.mMax.Set(mPos.x + radius, mPos.y + radius, 10.0f);
            area.mMin.Set(mPos.x - radius, mPos.y - radius, 0.0f);
            bool lit;
            if (((EBaseInstance *)((EStorable *)instance + 1))->GetBounds()->Overlap(area) && instance->HasInteractions())
                lit = true;
            else
                lit = false;
            if (mPlayer == 0)
                instance->SetHighlight(1, lit);
            else
                instance->SetHighlight(8, lit);
        }
    }
}

// Last in the file so that zeros follow its float in .rodata, as in the game.
InteractorModule::SimInteractor::SimInteractor()
    : field_0x188(0), mBeamTime(0.0f), mSnapTimer(0.0f), field_0x194(0), field_0x198(0), field_0x19c(0xffffffff),
      mPlumbBob(0), mOverlapPos(0.0f), mOverlapDistSq(3.4e38f), mLastOverlapPos(0.0f), field_0x210(0.0f),
      mOverlapObject(0), field_0x234(0), mSimSwitcherOpen(0), mRepeatDelay(0)
{
}
