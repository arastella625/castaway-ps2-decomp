// SAnimator2: setup, the update, props, and the inverse kinematics on uneven ground.

#include "game/animation/SAnimator2.h"

#include "common/EGlobal.h"
#include "common/ReconBuffer.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EModelManager.h"
#include "game/EHouse.h"
#include "game/animation/AnimProps.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/LowMotiveAnim.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/SmoothRoute.h"
#include "game/animation/TweakTools.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core2/cXPerson.h"

int SAnimator2::Initialize(cXPerson *person)
{
    mPerson = person;
    mAnimFlags &= ~1;
    mIdleFlags = 0;
    mESim = (ESim *)person->mESimPerson;
    mRoute = (TileList *)&person->mPath;
    mSmoothRoute = new SmoothRouteInterpolator(this);
    field_0x678 = -10000.0f;
    mRealDir = 0.0f;
    mPlayRate = 1.0f;
    mPauseMultiplier = 1.0f;
    mSpeedRatio = 0.0f;
    mSpeed = 0.0f;
    field_0x1c4 = 2;
    field_0x1c8 = 0;
    SetIdleInitialized(false);
    field_0x210 = 0;
    mMoodClip = 0;
    mMainClip = 0;
    mResumeClip = 0;
    mResume = 0;
    mLowMotive = 0;
    mIdleMotive = 0;
    mSnapToGrid = 0;
    mPendingAnimID = 0;
    mAwareness->Init(this, &mESim->mAnimController);
    return 1;
}

void SAnimator2::Update()
{
    UpdateInline();
}

// Deletes the particles of each bone, unless one of them is to go on over the next clip.
void SAnimator2::cleanupParticles(ParticleTrees *particles)
{
    RBIteratorPtrType *node = particles->Head();
    bool all = true;
    while (node) {
        ParticleTree *tree = ParticleTrees::GetValue(node);
        bool remove = true;
        for (RBIteratorPtrType *particle = tree->Head(); particle; particle = ERedBlackTree::Next(particle)) {
            if (ParticleTree::GetValue(particle)->GetShouldContinueOnSkillStart()) {
                remove = false;
                all = false;
            }
        }
        if (remove)
            tree->DeleteAll();
        node = ERedBlackTree::Next(node);
    }
    if (all)
        particles->DeleteAll();
}

void SAnimator2::removeAllProps()
{
    for (int i = 0; i < (int)mProps.size(); i++) {
        _modelman.DelRefAsync(mProps[i]->mId, 1);
        delete mProps[i];
    }
    mProps.erase(mProps.begin(), mProps.end());
}

// Sets the blend of the walk and run clips; below a ten-thousandth it ends.
inline void SAnimator2::UpdateWalkRunMonitoredTrack(f32 intensity)
{
    if (intensity >= 0.0001f) {
        mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, intensity, false);
    } else {
        mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, 0.0f, false);
        mMonitoredTrack = 0;
    }
}

void SAnimator2::DisableSmoothRoute()
{
    mAnimFlags = (mAnimFlags | 0x80000000) & ~0x40000000;
    mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x10000, 0.0001f);
    if (mMonitoredTrack) {
        if (mMonitoredTrack->mFlags & 2) {
            switch (mWalkRunStyle) {
            case 0:
                mSpeed = GetMovementVelocityFromStyle((eWalkRunStyle)0);
                UpdateWalkRunMonitoredTrack(1.0f);
                break;
            case 1:
            case 2:
                mSpeed = GetMovementVelocityFromStyle((eWalkRunStyle)1);
                UpdateWalkRunMonitoredTrack(0.0f);
                break;
            }
        }
        mMonitoredTrack = 0;
    }
    int style = mPerson->GetData(0x11);
    if (mWalkRunStyle != style) {
        mWalkRunStyle = style;
        mAnimFlags &= ~2;
    }
}

void SAnimator2::DeallocateStaticAnimationElements()
{
    typedef eastl::vector<EIWallPart *, eastl::allocator> WallPartArray;
    do {
        WallPartArray empty(eastl::allocator("EASTL vector"));
        empty.swap(s_wallPartArray);
    } while (0);
}

// Whether any limb's inverse kinematics is on.
bool SAnimator2::IsIKEnabled()
{
    for (u8 i = 0; i < 4; i++) {
        if (mIKData[i]->mEnabled)
            return true;
    }
    return false;
}

bool SAnimator2::IsLeftBoneLower()
{
    return mFootHeights[1] < mFootHeights[3];
}

// Raises the target of the leg on the higher ground.
void SAnimator2::AdjustIKTargetHeight(IKData *data, EMat4 &mat)
{
    f32 delta = GetSocialModeDelta();
    if (!data->IsArm() && ((data->IsLeft() && !IsLeftBoneLower()) || (!data->IsLeft() && IsLeftBoneLower())))
        data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], (GetIKLeftRightDelta() + delta) * 0.0625f);
}

// Wii: convertAnimationFormatToEngineFormat.
static inline void ToEngineFormat(const EVec3 &from, EVec3 &to)
{
    to.x = from.y * 0.0625f;
    to.y = from.x * 0.0625f;
    to.z = from.z * 0.0625f;
}

// Measures the ground under the four feet, when the Sim has moved or turned since the last time.
void SAnimator2::UpdateRaycastElevations()
{
    if (_globals.mDisableAdditionalRaycasting)
        return;
    EVec2 pos(mPos.x, mPos.y);
    if (mRaycastPos == pos && mRaycastDir == mRealDir)
        return;
    for (u32 i = 0; i < 4; i++) {
        if (_globals.mEnableUnevenTerrain) {
            EVec3 point;
            EVec3 from;
            EVec2 foot = GetRaycastPosition((eRaycastLocation)i);
            from.Set(foot.x, foot.y, 0.0f);
            ToEngineFormat(from, point);
            point.z = mRenderPos.z * 0.0625f;
            if (ERLevel::FindOuterLotIntersectionDown(point, 1000.0f, mFootHeights[i], (RaycastLastHit *)mFootHits[i]))
                mFootHeights[i] = 16.0f * mFootHeights[i];
        }
    }
    mRaycastPos = pos;
    mRaycastDir = mRealDir;
}

void SAnimator2::StartDefaultIdle()
{
    StdAnimIdx index = selectRandomIdle();
    int motive = shouldUseLowMotiveIdle();
    if (mIdleMotive && motive != mIdleMotive)
        UnloadOptionalIdleAnim();
    mIdleMotive = motive;
    bool mirrored;
    if (mIdleMotive) {
        if (mLongIdle)
            UnloadPendingLongIdleAnim();
        LoadOptionalIdleAnim(mirrored);
        if ((mAnimFlags & 0x100000) && !_animman.GetRef(mPendingLowMotiveAnim))
            return;
    }
    const AnimRef *ref;
    GetStdAnimRef(mPerson, index, ref, mirrored);
    EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1,
                                                          BlendingTweakTool::kBlendToDefaultIdle, 0);
    if (mAnimFlags & 0x100000) {
        if (mPendingLowMotiveAnim == ref->mId)
            mAnimFlags |= 0x8000000;
        ClearLowMotivePendingAnimInline();
    }
    UpdateTrackScale(track, mirrored);
    SetIdleAnimPlaybackParameters(track);
    SetSkillName(ref);
    selectIdleOverlay();
}

// The animator's part of a saved game. While reading, a prop whose model isn't in the game any
// more is dropped, and a clip that ran is kept aside to be resumed. From version 0x61 on it has
// the Sim's own look, if the Sim wears a costume.
void SAnimator2::ReconStream(ReconBuffer *buffer, int version)
{
    if (buffer->IsReading()) {
        s16 count;
        buffer->Recon16(&count, 1);
        for (int i = 0; i < count; i++) {
            EPropItem *prop = new EPropItem;
            buffer->ReconBool((bool *)&prop->field_0x4);
            buffer->Recon32((int *)&prop->mId, 1);
            if (_modelman.GetSize(prop->mId)) {
                mProps.push_back(prop);
                prop->mModel = (ERModel *)_modelman.AddRefAsync(prop->mId);
            } else {
                delete prop;
            }
        }
        bool animating = false;
        f32 time;
        int frame;
        int event;
        buffer->ReconBool(&animating);
        buffer->ReconFloat(&time, 1);
        buffer->ReconInt(&frame, 1);
        buffer->Recon32((int *)&mResumeClip, 1);
        buffer->ReconInt(&event, 1);
        if (animating) {
            field_0x17c = time;
            mEventFrame = frame;
            mResume = 1;
            field_0x19c = event;
        } else {
            mResumeClip = 0;
        }
        if (version >= 0x61) {
            bool costumed = mNonCostumedSimDescription != 0;
            buffer->ReconBool(&costumed);
            if (costumed) {
                if (mNonCostumedSimDescription) {
                    delete mNonCostumedSimDescription;
                    mNonCostumedSimDescription = 0;
                }
                mNonCostumedSimDescription = new CasSimDescription(false);
                mNonCostumedSimDescription->DoStream(buffer, 7, true);
            }
        }
        mCheckDrawCurtain = 1;
    } else {
        s16 count = mProps.size();
        buffer->Recon16(&count, 1);
        for (int i = 0; i < count; i++) {
            EPropItem *prop = mProps[i];
            buffer->ReconBool((bool *)&prop->field_0x4);
            buffer->Recon32((int *)&prop->mId, 1);
        }
        buffer->ReconBool((bool *)&field_0x198);
        buffer->ReconFloat(&field_0x17c, 1);
        buffer->ReconInt(&mEventFrame, 1);
        buffer->Recon32((int *)&mMainClip, 1);
        buffer->ReconInt(&field_0x19c, 1);
        bool costumed = mNonCostumedSimDescription != 0;
        buffer->ReconBool(&costumed);
        if (costumed)
            mNonCostumedSimDescription->DoStream(buffer, 7, true);
    }
}
