#include "game/cas/CasScene.h"

#include "common/EGlobal.h"
#include "engine/graphics/ERShader.h"
#define CASSCENE_DESTRUCTOR_OUT_OF_LINE
#include "game/cas/CasSceneInline.h"
#include "game/cas/CasTweakTool.h"

// Wii: in the file's unnamed namespace. A static initializer fills the two tables of vectors.
extern const EVec3 kSimPosDefault;      // 0x50A988
extern const EVec3 kPosSimCAR[6];       // 0x50A998
extern const f32 kRotationSimCAR[6];    // 0x4AF800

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
