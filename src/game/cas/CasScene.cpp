#include "game/cas/CasScene.h"

#include "common/EGlobal.h"
#include "engine/graphics/ERShader.h"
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
