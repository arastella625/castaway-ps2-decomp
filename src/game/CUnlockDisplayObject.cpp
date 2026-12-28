#include "game/ui/core/CUnlockDisplay.h"
#include "engine/core/EApp.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/ERModel.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/SimRenderer.h"
#include "game/level/EIStaticModel.h"

extern u32 _framecount; // 0x49FDB8

inline void ESim::UpdateQueuedOperationInline()
{
    _pApp->IsCallingThread();
    if (mQueuedOperation && field_0x76c <= 0)
        mQueuedOperation = 0;
}

inline int ESim::HasQueuedOperationInline() const
{
    return field_0x76c > 0 ? 1 : mQueuedOperation;
}

int CUnlockDisplayObject::IsActive()
{
    return mVisible && !mDone;
}

void CUnlockDisplayObject::SetMultiColorIndex(int index)
{
    mMultiColorIndex = index;
    if (mReady && mInstance->HasModifiableColor()) {
        mInstance->ModifyColor(index);
        mMultiColorIndex = -1;
    }
}

void CUnlockDisplayObject::Draw(ERC *erc)
{
    if (!mVisible)
        return;
    if (!mNotAnimated && mController) {
        mController->Compute(*mMatrix, _framecount);
        int count = mController->GetNodeCount();
        EMat4 *matrices = mController->GetNodeMatrices();
        if (mInstance->mData.mModel->field_0x9c)
            erc->ModelMatrixList(matrices, count);
        else
            erc->ModelMatrices(matrices, count);
        mInstance->DrawImmediate(erc, mController);
    } else {
        EMat4 mat;
        mat.Mult4x4(*mModel->GetScaleMatrix(), *mMatrix);
        erc->ModelMatrices(&mat, 1);
        mInstance->DrawImmediate(erc, 0);
    }
    mDrawn = 1;
}

bool CUnlockDisplayObject::ServiceDataReady()
{
    bool ready = false;
    if (!mModel)
        mModel = (ERModel *)_modelman.GetRef(mModelID);
    if (!mNotAnimated) {
        if (!mAnim)
            mAnim = _animman.GetRef(mAnimationID);
        if (mModel && mAnim)
            ready = true;
        return ready;
    }
    if (mModel)
        ready = true;
    return ready;
}

void CUnlockDisplayObject::Setup()
{
    if (!mNotAnimated) {
        // The controller's full size; EAnimController declares only its first 0x7C bytes.
        mController = new (operator new(0xB0)) EAnimController;
        mController->Init(mCharacterID, (eAnimatedObjectType)1, 0);
        mController->SetModelScaler(mModel->mScale);
    }
    mInstance->SetModel(mModelID, false, 0, 0);
}

CUnlockDisplayObjectSim::CUnlockDisplayObjectSim()
{
    mType = 2;
    field_0x88 = 0;
    mSim = 0;
    mController = 0;
}

void CUnlockDisplayObjectSim::Setup()
{
}

bool CUnlockDisplayObjectSim::ServiceDataReady()
{
    bool ready = true;
    if (!mSim || !mController || !mAnimationID)
        ready = false;
    mSim->UpdateQueuedOperationInline();
    if (mSim->HasQueuedOperationInline())
        ready = false;
    return ready;
}

void CUnlockDisplayObjectSim::Draw(ERC *erc)
{
    if (!mVisible || !mController)
        return;
    mSim->UpdateQueuedOperationInline();
    if (mSim->HasQueuedOperationInline())
        return;
    EMat4 mat;
    EAnimController::CalcOrientMatrix(mPos, mRot, EVec3(0.0f, 0.0f, 0.0f), mat);
    mController->Compute(mat, _framecount);
    int count = mController->GetNodeCount();
    EMat4 *matrices = mController->GetNodeMatrices();
    // Wii: ESim::DrawCharacterModel.
    SimRenderer::Render(erc, (SimModelTSC6 *)mSim->pad_0x728[0], mSim->mAnimController, 0, matrices, count,
                        false, true, true);
}
