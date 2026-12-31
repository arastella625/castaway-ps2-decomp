#include "game/cas/CasScene.h"

#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/TRect.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ELights.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/level/ELightGrid.h"
#include "game/level/ERLevel.h"
#include "game/level/LightingEntry.h"
#define CASSCENE_DESTRUCTOR_OUT_OF_LINE
#include "game/cas/CasSceneInline.h"
#include "game/cas/CasTweakTool.h"
#include "game/UIDB.h"
#include "game/cas/CasEvents.h"

// Wii: in the file's unnamed namespace. A static initializer fills the two tables of vectors.
extern const EVec3 kSimPosDefault;      // 0x50A988
extern const EVec3 kPosSimCAR[6];       // 0x50A998
extern const f32 kRotationSimCAR[6];    // 0x4AF800
extern const EVec3 kListenerDir;        // 0x50A9E0

CasScene::CasScene()
    : mLevel(0), mCameraPos(0.0f), mCameraTarget(0.0f), mMoveProgress(1.0f), mMoveDelay(0.0f),
      mZoom(0.0f), mCameraAngle(1), mLastCameraAngle(1), mFieldOfView(45.0f), mAmbientScore(0),
      mTimeStep(1), mAdvanceTime(1), mFromPos(0.0f), mToPos(0.0f), mZoomPos(0.0f),
      mZoomTarget(0.0f), mFromTarget(0.0f), mToTarget(0.0f), mMoveTime(0.0f), mNearPlane(0.25f),
      mFarPlane(50.0f), mWindow(0)
{
    mRefCount = 0;
    mWindow = new E3DWindow;
}

void CasScene::Init()
{
    SetProjectionParams(mFieldOfView, mNearPlane, mFarPlane);
    Reload();
    InitCamera(0);
    mAmbientScore = new AmbientScorePlayer;
    mAmbientScore->SetListenerCount(1);
    mAmbientScore->Load(GetAmbientScoreName());
    mAmbientScore->SetListenerCount(1);
    mAmbientScore->Start();
    mUpdated = 0;
}

void CasScene::Draw(ERC *erc)
{
    SetUpWindow(erc);
    _globals.mDefaultShader->Select(erc, 0);
    EMat4 orient;
    orient.Id();
    DrawRoom(erc, orient);
}

// Where the Sims stand: one place for the Sim being made, six for the crew. False past those.
bool CasScene::GetObjectPosition(u32 index, EVec3 &position, f32 &rotation)
{
    switch (index) {
    case 0:
        position = kSimPosDefault;
        rotation = 3.1415927f;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        position = kPosSimCAR[index - 1];
        rotation = kRotationSimCAR[index - 1];
        break;
    default:
        return false;
    }
    return true;
}

// 1 is every class's own ID, the other this interface's.
int CasScene::QueryInterface(u32 id, void **out)
{
    if (id == 1 || id == 0xdf5c48c6) {
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int CasScene::AddRef()
{
    return ++mRefCount;
}

int CasScene::Release()
{
    if (--mRefCount == 0) {
        delete this;
        return 0;
    }
    return mRefCount;
}

// The answers of a scene without a closing sequence, props or a crew.
u32 CasScene::MapSimIndexToCrewPosition(u32 index)
{
    return index;
}

void CasScene::GetSimOrient(u32 index, EMat4 &orient)
{
    orient.Id();
}

void CasScene::PlayClosingSequence()
{
}

int CasScene::IsClosingSequenceComplete()
{
    return 1;
}

int CasScene::IsClosingSequenceStarted()
{
    return 0;
}

void CasScene::PauseSequence()
{
}

void CasScene::UnpauseSequence()
{
}

f32 CasScene::GetSceneFade()
{
    return 1.0f;
}

EMidLotInstance *CasScene::GetPropForSim(u32 index)
{
    return 0;
}

int CasScene::GetPropBoneForSim(u32 index)
{
    return 0;
}

void CasScene::DrawRoom(ERC *erc, const EMat4 &orient)
{
}

void CasScene::DoFirstUpdate()
{
}

void CasScene::SetMediator(CasMediator *mediator)
{
    mMediator = mediator;
}

void CasScene::SetProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane)
{
    mFieldOfView = fieldOfView;
    mNearPlane = nearPlane;
    mFarPlane = farPlane;
}

// Puts the camera at an angle at once; HandleEventChangeFocus moves it between two.
void CasScene::InitCamera(u32 angle)
{
    if ((int)angle < 9) {
        mCameraAngle = angle;
        CameraAngle camera = m_cameraAngles[angle];
        EVec3 position(camera.position[0], camera.position[1], camera.position[2]);
        EVec3 target(camera.target[0], camera.target[1], camera.target[2]);
        _gCasTweakTool.SetCamera(position, target);
        mToPos = position;
        mCameraPos = mToPos;
        mToTarget = target;
        mCameraTarget = mToTarget;
        mMoveProgress = 1.0f;
    }
}

// Moves the camera to the part the screen is about; the family's screens only have two places.
void CasScene::HandleEventChangeFocus(const CasEventChangeFocus &event)
{
    if (UIDB::UIDBGetInt("CAS_mode") == 6) {
        switch (event.GetCurUIFocus()) {
        case 0:
            RepositionCamera(8, 1.0f, 0.0f);
            mAmbientScore->UpdateListener(0, kPosSimCAR[1], kListenerDir);
            break;
        case 1:
        case 2:
            RepositionCamera(0, 1.0f, 0.0f);
            mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        default:
            RepositionCamera(0, 1.0f, 0.0f);
            mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        }
        return;
    }
    switch (event.GetCurUIFocus()) {
    case 0x2:
    case 0x3:
    case 0x4:
    case 0x5:
    case 0x6:
    case 0x7:
    case 0x8:
    case 0x9:
    case 0xa:
    case 0xb:
    case 0x18:
    case 0x19:
    case 0x1a:
    case 0x1b:
    case 0x1c:
        RepositionCamera(1, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0xc:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x1d:
    case 0x1e:
    case 0x1f:
    case 0x20:
    case 0x21:
        RepositionCamera(4, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0xe:
    case 0xf:
    case 0x23:
    case 0x28:
        RepositionCamera(2, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0x10:
    case 0x25:
        RepositionCamera(3, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0x26:
        RepositionCamera(5, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0x29:
        RepositionCamera(6, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0x2a:
        RepositionCamera(7, 1.0f, 0.4f);
        mAmbientScore->UpdateListener(0, kSimPosDefault, kListenerDir);
        break;
    case 0:
    case 1:
    case 0x33:
        break;
    }
}

// Wii: g_simLightingTuning. Field names ours, from ApplyLighting.
struct SimLightingTuning {
    f32 mAmbient;     // 0x0  scale of the ambient light
    f32 mDirectional; // 0x4  scale of the others
    f32 mCameraLight; // 0x8  a light from the camera's side
    f32 mMinAmbient;  // 0xC
};
extern SimLightingTuning g_simLightingTuning; // 0x50BAF0
extern f32 _dt;

// Wii: HermiteBlend; the terms of the two slopes are gone on PS2, since every caller passes 0.
static inline f32 HermiteBlend(f32 t)
{
    return -2.0f * t * t * t + 3.0f * t * t;
}

static inline f32 Clamp(const f32 &value, const f32 &low, const f32 &high)
{
    return value >= low ? (value <? high) : low;
}

static inline f32 CalcColorIntensity(const EVec3 &color)
{
    return color.x * 0.3f + color.y * 0.59f + color.z * 0.11f;
}

// Wii: VectorRotate__5EMat4CFRC5EVec3.
static inline EVec3 VectorRotate(const EMat4 &m, const EVec3 &v)
{
    EVec3 result(v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0],
        v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1],
        v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2]);
    return result;
}

void CasScene::Update(f32 dt)
{
    UpdateCamera(dt);
    mAmbientScore->Update();
    if (mLevel) {
        if (!mUpdated) {
            mUpdated = true;
            DoFirstUpdate();
        }
        if (mAdvanceTime)
            mTime.mSeconds += mTimeStep;
        GetWeatherManager()->mShaderDT = _dt;
        GetWeatherManager()->Update(mTime);
        Level::CreatedLightingEntry entry;
        mLevel->OutsideLightsUpdate(mTime.GetTimeInHours(), entry, true);
        mLevel->Update();
    }
}

// The lights at a place in the room, up to four of them directional: the outside room's, and the
// nearest points turned into directional ones (as TreeBranchManager::DoLightingCalculations). A Sim
// gets them brighter, and one more from the camera's side.
void CasScene::ApplyLighting(ERC *erc, const EVec3 &pos, bool boost)
{
    ERLevel *level = _pEngine->GetCurrentLevel();
    if (!level)
        return;
    ELights lights;
    ELightGrid::RoomData &outside = level->GetLightGrid()->GetRoomData(0);
    if (outside.mAmbient.mLight)
        lights.mAmbient = outside.mAmbient.mColor;
    else
        lights.mAmbient = EVec3(0.0f);
    lights.mNumDirectional = 0;
    for (int i = 0; i < outside.mNumDirectional; i++) {
        const ELightGrid::LightData &from = outside.mDirectional[i];
        ELights::Directional &to = lights.mDirectional[i];
        to.mColor = from.mColor;
        to.mDirection = from.mPos;
        lights.mNumDirectional++;
    }
    level->GetLightsAtLocation(pos, 0, lights);
    int count = lights.mNumDirectional;
    for (int i = 0; i < lights.mNumPoints && count < 4; i++) {
        EVec3 offset = pos - lights.mPoints[i].mPosition;
        f32 length = Mag(offset);
        f32 scale = 1000000.0f;
        if (length > 0.000001f)
            scale = 1.0f / length;
        offset *= scale;
        f32 strength = lights.mPoints[i].mFalloff * scale;
        if (strength > 1.0f)
            strength = 1.0f;
        lights.mDirectional[count].mDirection = offset;
        strength *= strength;
        lights.mDirectional[count++].mColor = lights.mPoints[i].mColor * strength;
    }
    lights.mNumDirectional = count;
    lights.mNumPoints = 0;
    if (boost) {
        EVec3 ambient(lights.mAmbient);
        ambient *= g_simLightingTuning.mAmbient;
        f32 least = g_simLightingTuning.mMinAmbient;
        f32 intensity = CalcColorIntensity(ambient);
        if (intensity < least) {
            if (intensity < 0.000001f)
                ambient = EVec3(least);
            else
                ambient *= least / intensity;
        }
        lights.mAmbient = ambient;
        f32 scale = g_simLightingTuning.mDirectional;
        for (int i = 0; i < lights.mNumDirectional; i++)
            lights.mDirectional[i].mColor *= scale;
        for (int i = 0; i < lights.mNumPoints; i++)
            lights.mPoints[i].mColor *= scale;
        EVec3 direction(0.0f, 0.0f, -1.0f);
        EMat4 turn;
        turn.RotateY(-1.5707964f);
        direction = direction * turn;
        EVec3 camera = VectorRotate(mWindow->mCamera, direction);
        if (lights.mNumDirectional == 4)
            lights.mNumDirectional--;
        lights.mDirectional[lights.mNumDirectional].mDirection = camera;
        lights.mDirectional[lights.mNumDirectional].mColor = EVec3(g_simLightingTuning.mCameraLight);
        lights.mNumDirectional++;
    }
    erc->Lights(&lights);
}

// Moves the camera between two angles, or at rest zooms it with the right stick.
void CasScene::UpdateCamera(f32 dt)
{
    if (mMoveDelay > 0.0f) {
        mMoveDelay -= dt;
        if (mMoveDelay > 0.0f)
            return;
        mMoveDelay = 0.0f;
    }
    if (mMoveProgress >= 1.0f) {
        mLastCameraAngle = mCameraAngle;
        u32 filter = mMediator->GetControllerFilterId(0);
        EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        f32 stick = controller->GetStick(1, 1, filter);
        if (stick != 0.0f) {
            mZoom += 2.0f * -stick * _dt;
            mZoom = Clamp(mZoom, 0.0f, 1.0f);
            f32 blend = HermiteBlend(mZoom);
            mCameraPos = mFromPos + blend * (mZoomPos - mFromPos);
            mCameraTarget = mFromTarget + blend * (mZoomTarget - mFromTarget);
            _gCasTweakTool.SetCamera(mCameraPos, mCameraTarget);
        } else if (_globals.mEnableCasTweakUI) {
            _gCasTweakTool.GetCamera(mCameraPos, mCameraTarget);
        }
    } else {
        mMoveProgress += dt / mMoveTime;
        if (mMoveProgress > 1.0f)
            mMoveProgress = 1.0f;
        f32 blend = HermiteBlend(mMoveProgress);
        mCameraPos = mFromPos + blend * (mToPos - mFromPos);
        mCameraTarget = mFromTarget + blend * (mToTarget - mFromTarget);
        if (mMoveProgress >= 1.0f) {
            mFromPos = mCameraPos;
            mFromTarget = mCameraTarget;
        }
    }
}

void CasScene::SetUpWindow(ERC *erc)
{
    mWindow->SetProjection(mFieldOfView * (f32)_pGfx->mActualScreenYSize / (f32)_pGfx->mActualScreenXSize, _pGfx->GetScreenAspect(), mNearPlane, mFarPlane);
    mWindow->SetLookAt(mCameraPos, mCameraTarget, EVec3(0.0f, 0.0f, 1.0f));
    mWindow->SetViewport(TRect<f32>(0, 0, 1, 1));
    mWindow->Select(erc);
}
