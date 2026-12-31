#include "game/level/SequenceManager.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/Lot.h"

extern u32 _framecount; // 0x49FDB8

void SequenceManager::UpdateSequenceManager(f32 seconds)
{
    if (mSequenceType == 0 || field_0x4b0)
        return;
    f32 speed = 1.0f;
    cSimulator *simulator = GetSimulator();
    if (simulator)
        speed = simulator->TranslateSpeedToFloat((cSimulator::SimSpeed)simulator->GetSpeed());
    UpdateSequence(mSequenceType, seconds * speed);
    UpdateBackgroundObjectForCurrentSlide();
    mRenderManager.Update();
    if (mBackgrounds[mBackgroundCache])
        mBackgrounds[mBackgroundCache]->Update();
    if (mSequenceType == kCatamaranSequence) {
        LoadCatamaranModel();
        if (IsCatamaranModelLoaded())
            mCatamaran->Update();
    }
    LoadAllCommonModels();
    UpdateCommonModels();
    if (!mFader.IsFadingIn() && !mFader.IsFadingOut())
        CheckStartFade(seconds * speed);
    mFader.FadeUpdate(seconds * speed);
    if (mFader.IsFadedIn())
        mFader.FadeOut(3.0f);
}

void SequenceManager::RenderSequence(ERC *erc)
{
    if (mSequenceType != 0)
        mRenderManager.Render(erc);
    if (mBackgrounds[mBackgroundCache] && IsBackgroundModelLoaded(mBackgroundCache)) {
        mBackgrounds[mBackgroundCache]->DoAnimation();
        mBackgrounds[mBackgroundCache]->Draw(erc);
    }
    if (mSequenceType == kCatamaranSequence && IsCatamaranModelLoaded()
        && (mCatamaranSlide == 1 || mCatamaranSlide == 2)) {
        mCatamaran->DoAnimation();
        mCatamaran->Draw(erc);
    }
    // The last slide of both sequences shows the common models.
    if ((mSequenceType == kCatamaranSequence && mCatamaranSlide == 6)
        || (mSequenceType == kRadioRescueSequence && mRadioSlide == 6)) {
        if (AreCommonModelsLoaded())
            RenderCommonModels(erc);
    }
    if (mSequenceType != 0) {
        if (_globals.mDefaultShader)
            _globals.mDefaultShader->Select(erc, 0);
        erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(0.0f, 0.0f, 0.0f, mFader.GetFadeOpacity()), 0.0f);
    }
}

bool SequenceManager::AreCommonModelsLoaded()
{
    if (mNeedCommon)
        return false;
    bool loaded = true;
    for (u32 i = 0; i < kNumCommonModels; i++)
        loaded &= IsCommonModelLoaded((eCommonModels)i);
    return loaded;
}

void SequenceManager::UpdateCommonModels()
{
    if ((mSequenceType == kCatamaranSequence && mCatamaranSlide == 6)
        || (mSequenceType == kRadioRescueSequence && mRadioSlide == 6)) {
        for (u32 i = 0; i < kNumCommonModels; i++) {
            if (IsCommonModelLoaded((eCommonModels)i))
                mCommon[i]->Update();
        }
        // The third is held by the first Sim's bone 0x35.
        if (mCommon[2]) {
            EMat4 mat;
            mRenderManager.GetSimBoneOrientation(0, 0x35, mat);
            mCommon[2]->SetDrawMatrix(mat);
        }
    }
}

void SequenceManager::RenderCommonModels(ERC *erc)
{
    for (u32 i = 0; i < kNumCommonModels; i++) {
        if (IsCommonModelLoaded((eCommonModels)i)) {
            mCommon[i]->DoAnimation();
            mCommon[i]->Draw(erc);
        }
    }
}

inline void CachedSimRenderer::GetBoneOrientation(int node, EMat4 &mat)
{
    if (node < mAnim.GetNodeCount())
        mAnim.CalcNodeOrient(node, mat);
}

void CachedSimRenderManager::GetSimBoneOrientation(u32 sim, int node, EMat4 &mat)
{
    mat.Id();
    if (mSims[sim])
        mSims[sim]->GetBoneOrientation(node, mat);
}

#ifdef NON_MATCHING
// 0x33F978: 31 of 72 words match aligned, and one cause explains the rest: the compiler moves
// `sim + 4` and other sums up across the branches, which it stops doing once the loop is over
// its size limit, source lines and inlined blocks included. With an EMat4 constructor that
// calls an empty inline one for each of four rows, this source matches in every word. That
// constructor is in common/EVec3.h, a shared header, so it waits for a commit of its own.
// Wii: CachedSimRenderer::Update; inlined on PS2.
static inline void UpdateSim(CachedSimRenderer *sim)
{
    EMat4 mat;
    mat.Id();
    if (sim->mBoneRendering) {
        SequenceManager *manager = SequenceManager::GetSingleton();
        manager->GetSimOrientationForBoneRendering(sim->mIndex, mat);
    } else {
        EVec3 scale(1.0f, 1.0f, 1.0f);
        EVec3 rotation(0.0f, 0.0f, sim->mRotation);
        EAnimController::CalcOrientMatrix(sim->mPosition, rotation, scale, mat);
    }
    sim->mAnim.Update(0, 0, EVec3(1.0f));
    sim->mAnim.Compute(mat, _framecount);
}

void CachedSimRenderManager::Update()
{
    for (int i = 0; i < kNumSims; i++) {
        if (mRenderSim[i] && mSims[i])
            UpdateSim(mSims[i]);
    }
}
#endif

void CachedSimRenderManager::Render(ERC *erc)
{
    for (int i = 0; i < kNumSims; i++) {
        if (mRenderSim[i] && mSims[i])
            mSims[i]->Render(erc);
    }
}
