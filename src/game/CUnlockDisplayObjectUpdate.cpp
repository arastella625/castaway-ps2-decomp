#include "common/EVec3Length.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/ERModel.h"
#include "game/animation/SAnimator2.h"
#include "game/ui/core/CUnlockDisplay.h"

extern f32 _dt;         // 0x49FDC4
extern u32 _framecount; // 0x49FDB8

// Asks for the model and the animation, sets them up when both are there, waits for the display's
// trigger and then turns the model until the animation is over.
void CUnlockDisplayObject::Update()
{
    if (!mModelID)
        return;
    if (!mNotAnimated && (!mAnimationID || !mCharacterID))
        return;
    switch (mState) {
    case 0:
        _modelman.AddRefAsync(mModelID);
        if (!mNotAnimated)
            _animman.AddRefAsync(mAnimationID);
        mState = 1;
        break;
    case 1:
        if (ServiceDataReady()) {
            Setup();
            EMat4 mat;
            mat.Id();
            if (!mNotAnimated) {
                mController->SetTrackAnim((eTrackFlags)1, mAnimationID, -1, -1.0f, 0);
                mController->SetGlobalSpeed(1.0f);
                mController->SetPostComputeCallback(0, (u32)this);
                mController->SetTrackSpeed((eTrackFlags)0x20000, 1.0f);
            }
            EBound3 bound(0.0f);
            bound.Transform(mModel->mBound, mat);
            // One model is measured by hand.
            if (mModelID == 0xEA3318BC) {
                bound.mMin.x *= 0.3f;
                bound.mMax.x = -bound.mMin.x;
                bound.mMin.y *= 0.66f;
                bound.mMax.y = -bound.mMin.y;
                bound.mMin.z = 0.0f;
                bound.mMax.z *= 0.2f;
            }
            mRadius = Mag(bound.mMax - bound.mMin) * 0.5f;
            mRadius *= mModel->mScale;
            mCenter = bound.Center();
            mCenter *= mModel->mScale;
            mCenter.x += mMatrix->m[3][0];
            mCenter.y += mMatrix->m[3][1];
            mCenter.z += mMatrix->m[3][2];
            mState = 2;
        }
        break;
    case 2:
        mReady = 1;
        if (mMultiColorIndex >= 0)
            SetMultiColorIndex(mMultiColorIndex);
        if (mTrigger)
            mState = 3;
        break;
    case 3:
        mRot += mRotAdd * (60.0f * _dt);
        mVisible = 1;
        if (!mNotAnimated) {
            mController->Update(0, 0, EVec3(1.0f));
            mController->Compute(*mMatrix, _framecount);
            if (mController->IsTrackAnimComplete((eTrackFlags)0x20000)) {
                if (field_0x6c) {
                    mController->SetTrackSpeed((eTrackFlags)0x20000, 0.0f);
                    mController->SetTrackPos((eTrackFlags)0x20000, 0.999f, true);
                    mState = 4;
                } else if (mAnimationLoops) {
                    mController->RestartTrack((eTrackFlags)0x20000);
                } else {
                    mState = 4;
                }
            }
        }
        break;
    case 4:
        mDone = 1;
        break;
    }
}
