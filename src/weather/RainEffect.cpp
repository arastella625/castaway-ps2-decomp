#define CTILEPT_DECLARE_ONLY // the game calls the constructor and destructor here
#include "weather/RainEffect.h"
#include "common/EGlobal.h"
#include "common/EVec2Length.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EModelManager.h"
#include "game/EHouse.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/level/MidLotInstanceFactory.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Neighborhood.h"
#include "weather/WeatherManager.h"

extern const EVec3 _Z_AXIS; // 0x531238  Wii's name

MidLotInstanceFactory *MidLotInstanceFactory::InstanceOutOfLine()
{
    return GetSingleton();
}

RainEffect::RainEffect(u32 modelID, u32 characterID, u32 animID)
    : mModel(0), mRadius(15.0f), mCharacter(0), mAnim(0), mInstance(0), mNextAnimID(0),
      mNextAnim(0), mBlendTime(0.0f)
{
    mObject.mScale = EVec3(1.0f);
    mObject.mRotation = EVec3(0.0f);
    mObject.mPosition = EVec3(0.0f);
    mObject.mCharacterID = characterID;
    mObject.mModelID = modelID;
    mObject.mAnimID = animID;
    f32 x = 0.0f;
    f32 y = 0.0f;
    if (_globals.mHouse && _globals.mHouse->field_0x18) {
        x = _globals.mHouse->mPos.x;
        y = _globals.mHouse->mPos.y;
    }
    mHouseOffset.x = x;
    mHouseOffset.y = y;
    mCharacter = _characterman.EResourceManager::AddRefAsync(mObject.mCharacterID);
    mModel = (ERModel *)_modelman.EResourceManager::AddRefAsync(mObject.mModelID);
    mAnim = _animman.EResourceManager::AddRefAsync(mObject.mAnimID);
    if (mCharacter && mModel && mAnim)
        CreateRainInstance();
}

// Not matching: 76 of 79 words. The game loads mNextAnimID before mNextAnim, into the same
// registers as here; every order of the six reads and writes of the swap was tried.
#ifdef NON_MATCHING
// Returns whether the rain can be drawn. Until then each call looks whether the resources are
// there; after that, whether a new rate's animation is, and blends over to it.
int RainEffect::UpdateAssetLoad()
{
    if (mInstance) {
        if (mNextAnimID) {
            mNextAnim = _animman.GetRef(mNextAnimID);
            if (!mNextAnim)
                return 0;
            mInstance->GetAnimController()->SetTrackAnim((eTrackFlags)1,
                                                         mNextAnimID, 2, mBlendTime, 0);
            RELEASE_RESOURCE(mAnim);
            EResource *anim = mNextAnim;
            mNextAnim = 0;
            mObject.mAnimID = mNextAnimID;
            mNextAnimID = 0;
            mAnim = anim;
            SetRainShaderState();
        }
        return 1;
    }
    if (!mCharacter)
        mCharacter = _characterman.GetRef(mObject.mCharacterID);
    if (!mModel)
        mModel = (ERModel *)_modelman.GetRef(mObject.mModelID);
    if (!mAnim)
        mAnim = _animman.GetRef(mObject.mAnimID);
    if (!mCharacter || !mModel || !mAnim)
        return 0;
    return CreateRainInstance();
}
#endif

int RainEffect::CreateRainInstance()
{
    mInstance = MidLotInstanceFactory::InstanceOutOfLine()->CreateMidLotInstance(10, &mObject);
    if (!mInstance)
        return 0;
    ERLevel *level = _pEngine->GetCurrentLevel();
    if (!level)
        return 0;
    mInstance->SetLevel(level);
    EMat4 mat;
    mat.Id();
    EBoundSphere sphere;
    mModel->CalcOrientedBoundSphere(mat, sphere);
    mRadius = sphere.mRadius * mModel->mScale;
    mInstance->GetAnimController()->SetTrackAnim((eTrackFlags)1,
                                                 mObject.mAnimID, 2, 2.0f, 0);
    SetRainShaderState();
    return 1;
}

EVec2 RainEffect::GetPositionInFrontOfCamera(f32 distance)
{
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    EVec2 pos(window->mPosition.x - mHouseOffset.x, window->mPosition.y - mHouseOffset.y);
    EVec2 direction(window->mDirection.x, window->mDirection.y);
    Normalize(direction);
    EVec2 ahead = pos + direction * distance;
    return ahead;
}

// Tilts the rain by the wind: the drops fall 100 a second while the wind carries them along.
void RainEffect::SetWindAcceleration()
{
    WeatherManager *weather = Globs::pWeatherManager;
    f32 speed = weather->GetWindSpeed();
    EVec3 direction = -weather->GetWindDirection();
    EVec3 fall(direction.x * speed, direction.y * speed, speed + -100.0f);
    Normalize(fall);
    EMat4 mat;
    mat.LookAtDirect(_Z_AXIS, fall, 1.0f);
    mat[0].Normalize();
    mat[1].Normalize();
    mat[2].Normalize();
    mat[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    mMatrix = mat;
}

// Parked: 48 of 305 words differ; ours is one word shorter. The game keeps the address of the matrix's
// last row in a register where ours keeps the matrix's own, and in the loop the flag and the
// position trade registers. Tried: the row by operator[] (266), by a reference, gFixedWorld read at
// each use (53), eight forms of the loop. The jump into the loop is what stops the compiler from
// moving 0.0 and 2.0 out of it, as in the game.
#ifdef NON_MATCHING
void RainEffect::Draw(ERC *erc)
{
    if (!UpdateAssetLoad())
        return;
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (!window)
        return;
    bool forced = Globs::pWeatherManager->IsForceRain();
    bool overWater = false;
    bool found = false;
    EVec2 offset(0.0f);
    if (!forced) {
        f32 height = 0.0f;
        EVec2 eye = GetPositionInFrontOfCamera(height);
        CTilePt eyeTile(eye.y, eye.x, 0);
        cFixedWorld *world = gFixedWorld;
        if (world->GetRoom(eyeTile) && world->HasRoof(eyeTile)) {
            ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
            if (camera)
                height = camera->mHeightOverWater;
            if (window->mPosition.z < height + 3.0f)
                overWater = true;
            if (overWater) {
                EVec2 ahead = GetPositionInFrontOfCamera(15.0f);
                CTilePt aheadTile(ahead.y, ahead.x, 0);
                if (!world->GetRoom(aheadTile)) {
                    found = true;
                    offset.Set(ahead.x - eye.x, ahead.y - eye.y);
                    bool done = false;
                    f32 distance = 13.0f;
                    goto start;
                    do {
                        if (!(distance > 0.0f))
                            break;
                    start:
                        EVec2 pos = GetPositionInFrontOfCamera(distance);
                        CTilePt tile(pos.y, pos.x, 0);
                        if (!world->GetRoom(tile))
                            offset.Set(pos.x - eye.x, pos.y - eye.y);
                        else
                            done = true;
                        distance -= 2.0f;
                    } while (!done);
                }
            }
        }
    }
    EVec2 eye(window->mPosition.x, window->mPosition.y);
    EVec2 direction(window->mDirection.x, window->mDirection.y);
    Normalize(direction);
    EMat4 mat(window->mCamera);
    EVec2 centre = eye + direction * mRadius;
    EVec4 position(centre.x, centre.y, window->mPosition.z, 1.0f);
    if (overWater) {
        if (found) {
            position.x = centre.x + offset.x;
            position.y = centre.y + offset.y;
        } else {
            position.z = -100.0f;
        }
    }
    *(EVec4 *)mat.m[3] = position;
    EMat4 *matrix = mInstance->GetDrawMatrix();
    if (matrix) {
        (*matrix)[0] = mMatrix[0];
        (*matrix)[1] = mMatrix[1];
        (*matrix)[2] = mMatrix[2];
        (*matrix)[3] = *(EVec4 *)mat.m[3];
        mInstance->SetDrawMatrix(*matrix);
    }
    mInstance->Draw(erc);
}
#endif
