#include "weather/RainEffect.h"
#include "common/EGlobal.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EModelManager.h"
#include "game/EHouse.h"
#include "game/animation/SAnimator2.h"
#include "game/level/MidLotInstanceFactory.h"
#include "weather/WeatherManager.h"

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

