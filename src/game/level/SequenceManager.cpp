#include "game/level/SequenceManager.h"
#include "common/EGlobal.h"
#include "game/level/EMidLotInstance.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/GameData.h"
#include "engine/core/EEngine.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EModelManager.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/level/MidLotInstanceFactory.h"
#include "game/simulator/core/Lot.h"
#include "weather/WeatherManager.h"

#define RELEASE_RESOURCE(resource) \
    do {                           \
        if (resource) {            \
            (resource)->DelRef();  \
            (resource) = 0;        \
        }                          \
    } while (0)

// Wii's GetSingleton tests new's result before constructing; this compiler does not.
SequenceManager *SequenceManager::GetSingleton()
{
    if (!s_pSequenceManager)
        s_pSequenceManager = new SequenceManager;
    return s_pSequenceManager;
}

// Wii: if (mSequenceType == 0) around the whole body; field_0x4 gets a float constant there.
void SequenceManager::StartSequence(eSequenceType type)
{
    if (mSequenceType != 0)
        return;
    if (mButtonFilter == 0) {
        if (_globals.mScreenManager)
            _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4B);
        mButtonFilter = _pCtrlMan->GetController(0)->AddFilter(0xFFFFFFFF, "SequenceMgr", 100);
        if (_gd.mHud && _gd.mHud->mActionMenu)
            _gd.mHud->mActionMenu->CloseMenu(false);
    }
    H2DTarget::IncPause(true);
    GetNeighborhood()->GetSimCache()->ForceFillSimCache();
    ReleaseAllBackgroundModels();
    mRenderManager.AddAllCachedSimsForRendering();
    mSequenceType = type;
    mSlideTime = 0.0f;
    mCatamaranSlide = 0;
    mRadioSlide = 0;
    LoadBackgroundModel(1);
    mFader.FadeActivate();
    if (mSequenceType == 2)
        LoadCatamaranModel();
    LoadAllCommonModels();
    mRenderManager.TurnOffAllSims();
}

// Screen 0x4B is the credits' Flash screen; tree return code 1 and flow state 1 are the
// Wii's arguments.
void SequenceManager::EndCredits()
{
    H2DTarget::ReleasePause(true);
    if (mButtonFilter) {
        if (_globals.mScreenManager)
            _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4B);
        _pCtrlMan->GetController(0)->RemoveFilter(mButtonFilter);
        mButtonFilter = 0;
    }
    cXObject::overrideDialogReturnCode = 1;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
}

// Wii: (cache + 1) & 1, between the two caches.
void SequenceManager::SwapBackgroundCache()
{
    mBackgroundCache = (mBackgroundCache + 1) & 1;
}

// Both ask for the instance data and drop it. The Wii does the same, so what the state was
// to be is gone from both builds.
void SequenceManager::SetBackgroundShaderState(u32 cache)
{
    if (mBackgrounds[cache])
        mBackgrounds[cache]->GetInstanceData();
}

void SequenceManager::SetCatmaranShaderState()
{
    if (mCatamaran)
        mCatamaran->GetInstanceData();
}

void SequenceManager::UpdateSequence(eSequenceType type, f32 seconds)
{
    mSlideTime += seconds;
    if (mSlideTime >= GetCurrentSlideDuration())
        AdvanceSequence(type);
    if (mSlideTime >= GetCurrentSlideDuration() * 0.5f)
        LoadBackgroundModel((mBackgroundCache + 1) & 1);
}

void SequenceManager::AdvanceSequence(eSequenceType type)
{
    mSlideTime = 0.0f;
    mRenderManager.TurnOffAllSims();
    switch (type) {
    case kCatamaranSequence:
        AdvanceCatamaranSequence();
        break;
    case kRadioRescueSequence:
        AdvanceRadioRescueSequence();
        break;
    }
    SetUpCameraForCurrentStage();
    PositionsSimsForCurrent();
    AnimateSimsForCurrent();
    if (!mBackgroundLoading[mBackgroundCache])
        ReleaseBackgroundModel(mBackgroundCache);
    SwapBackgroundCache();
    PositionBackgroundModel(mBackgroundCache);
    UpdateBackgroundObjectForCurrentSlide();
    mNeedBackground = true;
}

// Camera mode 5 stands still where it is put; mode 4 gives the camera back when no sequence
// is left.
void SequenceManager::SetUpCameraForCurrentStage()
{
    ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
    if (mStaticCamera && mSequenceType == 0) {
        camera->SetMode((ESimsCam::CameraMode)4);
        mStaticCamera = false;
    } else {
        if (camera->mMode != 5) {
            camera->SetMode((ESimsCam::CameraMode)5);
            mStaticCamera = true;
        }
        EVec3 lookAt = GetCurrentSlideCameraLookAt();
        EVec3 pos = GetCurrentSlideCameraPos();
        camera->UpdateStaticCamera(lookAt, pos);
    }
}

// Called above this point and inlined below it, so the game's source has it inline here.
inline f32 SequenceManager::GetCurrentSlideDuration()
{
    switch (mSequenceType) {
    case kCatamaranSequence:
        return kCatDuration[mCatamaranSlide];
    case kRadioRescueSequence:
        return kRadioDuration[mRadioSlide];
    }
    return 0.0f;
}

EVec3 SequenceManager::GetCurrentSlideCameraLookAt()
{
    switch (mSequenceType) {
    case kCatamaranSequence:
        return kCatCameraLookAt[mCatamaranSlide] + GetCurrentOffset();
    case kRadioRescueSequence:
        return kRadioCameraLookAt[mRadioSlide] + GetCurrentOffset();
    }
    return kDefaultStageCameraLookAt;
}

EVec3 SequenceManager::GetCurrentSlideCameraPos()
{
    switch (mSequenceType) {
    case kCatamaranSequence:
        return kCatCameraPos[mCatamaranSlide] + GetCurrentOffset();
    case kRadioRescueSequence:
        return kRadioCameraPos[mRadioSlide] + GetCurrentOffset();
    }
    return kDefaultStageCameraPos;
}

void SequenceManager::PositionsSimsForCurrent()
{
    switch (mSequenceType) {
    case kCatamaranSequence:
        PositionsSimsForCatamaranSequence();
        break;
    case kRadioRescueSequence:
        PositionsSimsForRadioSequence();
        break;
    }
}

// The catamaran's first joint places the Sims that ride on it.
void SequenceManager::GetSimOrientationForBoneRendering(u32 sim, EMat4 &mat)
{
    mat.Id();
    if (IsCatamaranModelLoaded())
        mCatamaran->GetAnimController()->CalcNodeOrient(0, mat);
}

void SequenceManager::PositionsSimsForCatamaranSequence()
{
    if (mCatamaranSlide == 2) {
        mRenderManager.TurnOnBoneRendering();
    } else {
        mRenderManager.TurnOffBoneRendering();
        for (u32 i = 0; i < kNumSims; i++)
            mRenderManager.SetSimPosition(i, kCatSequenceSimLocs[mCatamaranSlide][i] + GetCurrentOffset());
    }
}

void SequenceManager::PositionsSimsForRadioSequence()
{
    mRenderManager.TurnOffBoneRendering();
    for (u32 i = 0; i < kNumSims; i++)
        mRenderManager.SetSimPosition(i, kRadioSequenceSimLocs[mRadioSlide][i] + GetCurrentOffset());
}

void SequenceManager::AnimateSimsForCurrent()
{
    switch (mSequenceType) {
    case kCatamaranSequence:
        AnimateSimsForCatamaranSequence();
        break;
    case kRadioRescueSequence:
        AnimateSimsForRadioSequence();
        break;
    }
}

void SequenceManager::AnimateSimsForCatamaranSequence()
{
    for (u32 i = 0; i < kNumSims; i++)
        mRenderManager.SetSimAnimation(i, kCatSequenceSimAnimations[mCatamaranSlide][i]);
}

void SequenceManager::AnimateSimsForRadioSequence()
{
    for (u32 i = 0; i < kNumSims; i++)
        mRenderManager.SetSimAnimation(i, kRadioSequenceSimAnimations[mRadioSlide][i]);
}

// Answer 0 closes the sequence as EndCredits does, without the change of game state; any
// other starts the credits.
void SequenceManager::DialogYesNoSelectionCallback(int selection)
{
    if (selection == 0) {
        switch (field_0xe8) {
        case 1:
            GetWeatherManager()->SetSunMoonAdditionalOffset(EVec3(0.0f, 0.0f, 0.0f));
            H2DTarget::ReleasePause(true);
            if (mButtonFilter) {
                if (_globals.mScreenManager)
                    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4B);
                _pCtrlMan->GetController(0)->RemoveFilter(mButtonFilter);
                mButtonFilter = 0;
            }
            cXObject::overrideDialogReturnCode = 1;
            break;
        }
    } else {
        switch (field_0xe8) {
        case 1:
            mCredits.StartCredits();
            break;
        }
    }
}

// Every sequence plays at noon under a clear sky.
void SequenceManager::SetupInitialSequenceStage()
{
    GameTime time(GetSimulator()->GetCurrentGameTime());
    s16 year, month, day, hour, minute, second;
    time.GetTimeParts(year, month, day, hour, minute, second);
    time.SetTime(year, month, day, 12, 0, 0);
    GetSimulator()->SetGameTime(time);
    GetWeatherManager()->SetSunMoonAdditionalOffset(GetCurrentOffset());
    GetWeatherManager()->SetWeatherState("clear", 0, true);
}

bool SequenceManager::IsBackgroundModelLoaded(u32 cache)
{
    if (mBackgrounds[cache])
        return true;
    u32 character = mBackgroundObjects[cache].mCharacterID;
    u32 anim = mBackgroundObjects[cache].mAnimID;
    u32 model = mBackgroundObjects[cache].mModelID;
    if (!character || !anim || !model)
        return false;
    if (!(mBackgroundCharacters[cache] = _characterman.GetRef(character)))
        return false;
    if (!(mBackgroundModels[cache] = _modelman.GetRef(model)))
        return false;
    if (mBackgroundObjects[cache].mAnimID) {
        if (!(mBackgroundAnims[cache] = _animman.GetRef(anim)))
            return false;
    }
    mBackgrounds[cache] = MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(
        13, &mBackgroundObjects[cache]);
    if (!mBackgrounds[cache])
        return false;
    ERLevel *level = _pEngine->GetCurrentLevel();
    if (!level)
        return false;
    mBackgrounds[cache]->SetLevel(level);
    SetBackgroundShaderState(cache);
    mBackgroundLoading[cache] = false;
    PositionBackgroundModel(cache);
    return true;
}

// Asks for the next slide's background, once a slide: AdvanceSequence sets mNeedBackground.
// 12 of 182 words differ, all saved registers: the game keeps cache in s2 and the model's id in
// s4, ours has them the other way round. Tried: the three references in and out of do-while
// blocks (16 to 29), the id stores in one (172), early returns and nested tests (24 to 84).
#ifdef NON_MATCHING
void SequenceManager::LoadBackgroundModel(u32 cache)
{
    if (mNeedBackground && !mBackgroundLoading[cache]) {
        u32 character = GetNextSlideBackground(kAssetCharacter);
        u32 model = GetNextSlideBackground(kAssetModel);
        u32 anim = GetNextSlideBackground(kAssetAnim);
        if (character && model && anim) {
            ReleaseBackgroundModel(cache);
            mBackgroundObjects[cache].mScale = EVec3(1.0f);
            mBackgroundObjects[cache].mRotation = EVec3(0.0f);
            mBackgroundObjects[cache].mPosition = EVec3(0.0f);
            mBackgroundObjects[cache].mCharacterID = character;
            mBackgroundObjects[cache].mModelID = model;
            mBackgroundObjects[cache].mAnimID = anim;
            do {
                if (mBackgroundObjects[cache].mCharacterID)
                    _characterman.EResourceManager::AddRefAsync(mBackgroundObjects[cache].mCharacterID);
            } while (0);
            _modelman.EResourceManager::AddRefAsync(mBackgroundObjects[cache].mModelID);
            do {
                if (mBackgroundObjects[cache].mAnimID)
                    _animman.EResourceManager::AddRefAsync(mBackgroundObjects[cache].mAnimID);
            } while (0);
            mBackgroundLoading[cache] = true;
            mNeedBackground = false;
        }
    }
}
#endif

void SequenceManager::ReleaseBackgroundModel(u32 cache)
{
    RELEASE_RESOURCE(mBackgroundAnims[cache]);
    RELEASE_RESOURCE(mBackgroundModels[cache]);
    RELEASE_RESOURCE(mBackgroundCharacters[cache]);
    if (mBackgrounds[cache]) {
        mBackgrounds[cache]->SafeDelete();
        mBackgrounds[cache] = 0;
    }
    mBackgroundObjects[cache].mAnimID = 0;
    mBackgroundObjects[cache].mCharacterID = 0;
    mBackgroundObjects[cache].mModelID = 0;
    mBackgroundLoading[cache] = false;
}

void SequenceManager::ReleaseAllBackgroundModels()
{
    for (u32 i = 0; i < kNumBackgrounds; i++)
        ReleaseBackgroundModel(i);
    mBackgroundCache = 0;
    mNeedBackground = true;
}

void SequenceManager::UpdateBackgroundObjectForCurrentSlide()
{
    if (mBackgroundObjects[mBackgroundCache].mCharacterID
        && IsBackgroundModelLoaded(mBackgroundCache))
        IsBackgroundModelLoaded((mBackgroundCache + 1) & 1);
}

// Asks whether the given cache is loaded, then moves the current one. Both callers pass a
// cache that is, or is about to be, the current one.
// 6 of 49 words differ: v0 and v1 are swapped in the first row of the last matrix copy. Tried:
// the copy through references, an index local, the member itself, four bodies of operator=.
#ifdef NON_MATCHING
void SequenceManager::PositionBackgroundModel(u32 cache)
{
    if (IsBackgroundModelLoaded(cache)) {
        EMat4 *mat = mBackgrounds[mBackgroundCache]->GetDrawMatrix();
        mat->Id();
        mat->PostTranslate(GetCurrentOffset());
        mBackgrounds[mBackgroundCache]->SetDrawMatrix(*mat);
    }
}
#endif

// Starts the fade three quarters of a second before the slide ends.
void SequenceManager::CheckStartFade(f32 seconds)
{
    if (mSlideTime >= GetCurrentSlideDuration() - 0.75f - seconds)
        mFader.FadeIn(0.75f);
}

bool SequenceManager::IsCatamaranModelLoaded()
{
    if (mNeedCatamaran)
        return false;
    if (mCatamaran)
        return true;
    u32 character = mCatamaranObject.mCharacterID;
    u32 anim = mCatamaranObject.mAnimID;
    u32 model = mCatamaranObject.mModelID;
    if (!character || !anim || !model)
        return false;
    if (!(mCatamaranCharacter = _characterman.GetRef(character)))
        return false;
    if (!(mCatamaranModel = _modelman.GetRef(model)))
        return false;
    if (!(mCatamaranAnim = _animman.GetRef(anim)))
        return false;
    mCatamaran = MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(0, &mCatamaranObject);
    if (!mCatamaran)
        return false;
    ERLevel *level = _pEngine->GetCurrentLevel();
    if (!level)
        return false;
    mCatamaran->SetLevel(level);
    SetCatmaranShaderState();
    mCatamaranLoading = false;
    PositionCatamaranForNewSlide();
    return true;
}

void SequenceManager::LoadCatamaranModel()
{
    if (mNeedCatamaran && !mCatamaranLoading) {
        u32 character = 0xCD92AB0E;
        u32 model = 0xCD92AB0E;
        u32 anim = 0xCE3B10F7;
        ReleaseCatamaranModel();
        mCatamaranObject.mScale = EVec3(1.0f);
        mCatamaranObject.mRotation = EVec3(0.0f);
        mCatamaranObject.mPosition = EVec3(0.0f);
        mCatamaranObject.mCharacterID = character;
        mCatamaranObject.mModelID = model;
        mCatamaranObject.mAnimID = anim;
        _characterman.EResourceManager::AddRefAsync(mCatamaranObject.mCharacterID);
        _modelman.EResourceManager::AddRefAsync(mCatamaranObject.mModelID);
        if (mCatamaranObject.mAnimID)
            _animman.EResourceManager::AddRefAsync(mCatamaranObject.mAnimID);
        mNeedCatamaran = false;
        mCatamaranLoading = true;
    }
}

void SequenceManager::ReleaseCatamaranModel()
{
    RELEASE_RESOURCE(mCatamaranAnim);
    RELEASE_RESOURCE(mCatamaranModel);
    RELEASE_RESOURCE(mCatamaranCharacter);
    if (mCatamaran) {
        mCatamaran->SafeDelete();
        mCatamaran = 0;
    }
    mCatamaranObject.mAnimID = 0;
    mCatamaranObject.mCharacterID = 0;
    mCatamaranObject.mModelID = 0;
    mCatamaranLoading = false;
}

// Slide 2 turns the boat half round; slide 1 stands it at its own place.
void SequenceManager::PositionCatamaranForNewSlide()
{
    if (IsCatamaranModelLoaded()) {
        EMat4 *mat = mCatamaran->GetDrawMatrix();
        mat->Id();
        if (mat) {
            if (mCatamaranSlide == 2)
                mat->PostRotateZ(3.14159265f);
            mat->PostTranslate(GetCurrentOffset());
            if (mCatamaranSlide == 1)
                mat->PostTranslate(kCatamaranLocator);
            mCatamaran->SetDrawMatrix(*mat);
        }
    }
}

bool SequenceManager::IsCommonModelLoaded(eCommonModels model)
{
    if (mCommon[model])
        return true;
    u32 character = mCommonObjects[model].mCharacterID;
    u32 anim = mCommonObjects[model].mAnimID;
    u32 modelID = mCommonObjects[model].mModelID;
    if (!character || !anim || !modelID)
        return false;
    if (!(mCommonCharacters[model] = _characterman.GetRef(character)))
        return false;
    if (!(mCommonModels[model] = _modelman.GetRef(modelID)))
        return false;
    if (!(mCommonAnims[model] = _animman.GetRef(anim)))
        return false;
    mCommon[model] = MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(
        0, &mCommonObjects[model]);
    if (!mCommon[model])
        return false;
    ERLevel *level = _pEngine->GetCurrentLevel();
    if (!level)
        return false;
    mCommon[model]->SetLevel(level);
    SetCommonModelShaderState(model);
    mCommonLoading[model] = false;
    return true;
}

void SequenceManager::LoadCommonModel(eCommonModels model)
{
    if (!mCommonLoading[model]) {
        u32 character = GetCommonModelResourceID(model, kAssetCharacter);
        u32 modelID = GetCommonModelResourceID(model, kAssetModel);
        u32 anim = GetCommonModelResourceID(model, kAssetAnim);
        if (character && modelID && anim) {
            ReleaseCommonModel(model);
            mCommonObjects[model].mScale = EVec3(1.0f);
            mCommonObjects[model].mRotation = EVec3(0.0f);
            mCommonObjects[model].mPosition = EVec3(0.0f);
            mCommonObjects[model].mCharacterID = character;
            mCommonObjects[model].mModelID = modelID;
            mCommonObjects[model].mAnimID = anim;
            if (mCommonObjects[model].mCharacterID)
                _characterman.EResourceManager::AddRefAsync(mCommonObjects[model].mCharacterID);
            _modelman.EResourceManager::AddRefAsync(mCommonObjects[model].mModelID);
            if (mCommonObjects[model].mAnimID)
                _animman.EResourceManager::AddRefAsync(mCommonObjects[model].mAnimID);
            mCommonLoading[model] = true;
        }
    }
}

void SequenceManager::ReleaseCommonModel(eCommonModels model)
{
    RELEASE_RESOURCE(mCommonAnims[model]);
    RELEASE_RESOURCE(mCommonModels[model]);
    RELEASE_RESOURCE(mCommonCharacters[model]);
    if (mCommon[model]) {
        mCommon[model]->SafeDelete();
        mCommon[model] = 0;
    }
    mCommonObjects[model].mAnimID = 0;
    mCommonObjects[model].mCharacterID = 0;
    mCommonObjects[model].mModelID = 0;
    mCommonLoading[model] = false;
}

void SequenceManager::LoadAllCommonModels()
{
    if (mNeedCommon) {
        for (u32 i = 0; i < kNumCommonModels; i++)
            LoadCommonModel((eCommonModels)i);
        mNeedCommon = false;
    }
}

void SequenceManager::SetCommonModelShaderState(eCommonModels model)
{
    if (mCommon[model])
        mCommon[model]->GetInstanceData();
}

// The third model keeps its own place.
void SequenceManager::PositionCommonModelsForNewSlide()
{
    for (u32 i = 0; i < kNumCommonModels; i++) {
        if (IsCommonModelLoaded((eCommonModels)i) && i != 2) {
            EMat4 *mat = mCommon[i]->GetDrawMatrix();
            mat->Id();
            if (mat) {
                mat->PostTranslate(GetCurrentOffset());
                mCommon[i]->SetDrawMatrix(*mat);
            }
        }
    }
}

#ifdef NON_MATCHING
// Parked: every word is right, and so are the two thunks it makes (0x197E18 and 0x197E40). It
// takes the address of DialogYesNoSelectionCallback, which is not virtual, and the rebuild links
// such a function only under a line in rebuild/exceptions.txt.
void SequenceManager::SpawnYesNoDialog(eDialogNavOptions nav, const u16 *text, const u16 *title,
                                       int selected, CBFunctor1<int> *callback)
{
    mDialog.field_0xc = 0;
    mDialog.mNumButtons = 2;
    mDialog.field_0x34 = _globals.GetNewUIString("yes", 0);
    mDialog.field_0x38 = _globals.GetNewUIString("no", 0);
    mDialog.field_0x4 = selected;
    mDialog.field_0x2c = text;
    mDialog.field_0x30 = title;
    mDialog.field_0x20 = 0;
    mDialog.field_0x14 = 0;
    if (callback)
        mDialog.mSelectionFunctor = *callback;
    else
        mDialog.mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this,
                                                &SequenceManager::DialogYesNoSelectionCallback);
    mDialog.mZeroInputFunctor =
        makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::ZeroInputCallback);
    mDialog.mClosedFunctor =
        makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::DialogClosedCallback);
    field_0xe8 = nav;
    mDialog.SpawnDialog();
}
#endif
