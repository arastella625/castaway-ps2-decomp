#include "game/level/SequenceManager.h"

SequenceManager::SequenceManager()
    : mSequenceType(0), mSlideTime(0.0f), mBackgroundCache(0), mNeedBackground(true), mCatamaranModel(0),
      mCatamaranCharacter(0), mCatamaranAnim(0), mCatamaran(0), mNeedCatamaran(true), mCatamaranLoading(false),
      mNeedCommon(true), mButtonFilter(0), field_0x4b0(0), mStaticCamera(false)
{
    for (u32 i = 0; i < kNumBackgrounds; i++) {
        mBackgroundModels[i] = 0;
        mBackgroundCharacters[i] = 0;
        mBackgroundAnims[i] = 0;
        mBackgrounds[i] = 0;
        mBackgroundObjects[i].mAnimID = 0;
        mBackgroundObjects[i].mCharacterID = 0;
        mBackgroundObjects[i].mModelID = 0;
        mBackgroundLoading[i] = false;
    }
    mCatamaranObject.mAnimID = 0;
    mCatamaranObject.mCharacterID = 0;
    mCatamaranObject.mModelID = 0;
    for (u32 j = 0; j < kNumCommonModels; j++) {
        mCommonModels[j] = 0;
        mCommonCharacters[j] = 0;
        mCommonAnims[j] = 0;
        mCommon[j] = 0;
        mCommonObjects[j].mAnimID = 0;
        mCommonObjects[j].mCharacterID = 0;
        mCommonObjects[j].mModelID = 0;
        mCommonLoading[j] = false;
    }
}
