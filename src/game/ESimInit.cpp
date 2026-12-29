#include "common/EString.h"
#include "engine/core/EClockMan.h"
#include "engine/manager/EAnimManager.h"
#include "game/ESims3DHead.h"
#include "game/SimCache.h"
#include "game/animation/AdultSimAnimator.h"
#include "game/animation/BoarAnimator.h"
#include "game/animation/ChimpAnimator.h"
#include "game/animation/QTimer.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/SimModelTSC6.h"
#include "game/level/EIStaticModel.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"

static inline CasSimDescription *Description(cXPerson *person) { return (CasSimDescription *)person->GetSimDescription(); }

// Wii's name, a member there; the header doesn't name the field at 0x5c.
static inline void SetGlobalSpeed(EAnimController &controller, f32 speed) { *(f32 *)&controller.pad_0x50[3] = speed; }

// The Sim's shadow: a flat model for people, or the animal's own skeleton, a little off the ground.
void ESim::InitShadow()
{
    if (mShadow && !mShadow->mData.mModel) {
        EMat4 mat;
        mat = mOrient;
        mat.PostTranslate(EVec3(0.0f, 0.0f, 0.1f));
        u32 model = 0;
        if (Description(mPerson))
            model = 0x6EF2F2DA;
        else if (IsChimp())
            model = 0x12003CA9;
        else if (IsBoar())
            model = 0x887DF042;
        mShadow->SetModel(model, false, (EInstance *)this, &mAnimController);
        mShadow->SetOrient(mat);
        mShadow->mShadowInterpolated = 1;
        mShadow->Init();
    }
}

// Starts the skeleton in its rest pose and loads what the animator always needs.
void ESim::InitAnimation()
{
    if (IsChimp()) {
        mAnimController.Init(0x12003CA9, (eAnimatedObjectType)0, 0);
        mAnimController.SetTrackAnim((eTrackFlags)1, 0x61A944FE, -1, -1.0f, 0);
        for (u32 i = 0; i < ChimpAnimator::s_nNumRequiredAnimations; i++)
            _animman.EResourceManager::AddRef(ChimpAnimator::s_lRequiredAnimations[i], 0, 0);
    } else if (IsBoar()) {
        mAnimController.Init(0x887DF042, (eAnimatedObjectType)0, 0);
        mAnimController.SetTrackAnim((eTrackFlags)1, 0x1C230D0C, -1, -1.0f, 0);
        for (u32 i = 0; i < BoarAnimator::s_nNumRequiredAnimations; i++)
            _animman.EResourceManager::AddRef(BoarAnimator::s_lRequiredAnimations[i], 0, 0);
    } else {
        // Both sexes have the same skeleton.
        if (IsMale())
            mAnimController.Init(0x1FB80AF4, (eAnimatedObjectType)0, 0);
        else
            mAnimController.Init(0x1FB80AF4, (eAnimatedObjectType)0, 0);
        EACTrack *track = mAnimController.SetTrackAnim((eTrackFlags)1, 0xC00A15D1, -1, -1.0f, 0);
        mAnimController.SetTrackPos(track, 0.95f, true);
        for (u32 i = 0; i < AdultSimAnimator::s_nNumRequiredAnimations; i++)
            _animman.EResourceManager::AddRef(AdultSimAnimator::s_lRequiredAnimations[i], 0, 0);
    }
    SetGlobalSpeed(mAnimController, 1.0f);
}

void ESim::UnloadRequiredAnimations()
{
    if (mPerson->IsPet()) {
        Description(mPerson)->GetSimType();
    } else if (IsChimp()) {
        for (u32 i = 0; i < ChimpAnimator::s_nNumRequiredAnimations; i++)
            _animman.DelRef(ChimpAnimator::s_lRequiredAnimations[i], 1);
    } else if (IsBoar()) {
        for (u32 i = 0; i < BoarAnimator::s_nNumRequiredAnimations; i++)
            _animman.DelRef(BoarAnimator::s_lRequiredAnimations[i], 1);
    } else {
        for (u32 i = 0; i < AdultSimAnimator::s_nNumRequiredAnimations; i++)
            _animman.DelRef(AdultSimAnimator::s_lRequiredAnimations[i], 1);
    }
}

// Takes the Sim's model from the cache, or makes one, and its picture's window.
void ESim::InitNormalSim()
{
    QTimer timer;
    timer.field_0x4 = _pClockMan->GetSec(&_sysclock);
    timer.field_0x4 = _pClockMan->GetSec(&_sysclock);
    field_0x790 = 1;
    mChangingSuit = 0;
    if (!ReadModelFromCache()) {
        mSimModel = new SimModelTSC6;
        mSimModel->Init(Description(mPerson), false);
        EString name;
        mPerson->GetSelector()->GetSkinName(name, false);
        mSimModel->CreateSkin(name.c_str());
        mSimModel->ChangeClothing(true, false);
        if (Description(mPerson)) {
            Description(mPerson)->SetAllClothingItemsFromInventory(mPerson->GetNeighborID());
            mPerson->GetNeighbor()->SetNeighborPersonData(0x26, Description(mPerson)->GetSkinColor());
        }
    } else {
        if (Description(mPerson))
            Description(mPerson)->SetAllClothingItemsFromInventory(mPerson->GetNeighborID());
        UpdateSimModel();
    }
    mHead = new ESims3DHead(this);
}

// Whether the cache had this Sim's model. The model it had before goes.
bool ESim::ReadModelFromCache()
{
    if (mPerson->GetServiceNPC())
        return false;
    if (mPerson && mPerson->GetPersonData(2))
        return false;
    u32 guid = mPerson->GetSelector()->GetGUID();
    SimModelTSC6 *model = GetNeighborhood()->GetSimCache()->GetModelFromCacheByGUIDOutOfLine(guid);
    if (!model)
        return false;
    if (mSimModel != model) {
        delete mSimModel;
        mSimModel = model;
    }
    mSimModel->SetSimDescription(Description(mPerson));
    return true;
}

// Hands the model to the cache, unless the Sim is changing. With `release` the Sim lets go of it
// whatever happens. Whether the cache took it.
bool ESim::TryCacheModel(bool release)
{
    if (mPerson->GetServiceNPC())
        return false;
    if ((mPerson && mPerson->GetPersonData(2)) || mChangingSuit || mPendingAnim != -1) {
        if (release && mSimModel) {
            SimModelTSC6 *model =
                GetNeighborhood()->GetSimCache()->GetModelFromCacheByGUIDOutOfLine(mPerson->GetSelector()->GetGUID());
            if (model && model == mSimModel) {
                GetNeighborhood()->GetSimCache()->ClearOneSimFromCache(mPerson->GetSelector()->GetGUID());
                mSimModel = 0;
            }
            delete mSimModel;
            mSimModel = 0;
        }
        return false;
    }
    bool cached = false;
    if (mPerson) {
        GetNeighborhood()->GetSimCache()->TransferModelToCache(mPerson->GetSelector()->GetGUID(), mSimModel);
        cached = true;
    }
    if (release && !cached) {
        delete mSimModel;
        mSimModel = 0;
    } else if (release) {
        mSimModel = 0;
    }
    return cached;
}
