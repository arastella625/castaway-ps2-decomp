#include "game/animation/SAnimator2.h"

#include "base/core/EVec3Decomp.h"
#include "common/EGlobal.h"
#include "common/FastSqrt.h"
#include "engine/manager/EAnimManager.h"
#include "game/EHouse.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/SmoothRoute.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

extern f32 _dt; // 0x49FDC4
extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

// Following a route: wading, the direction faced, the end of a walk, and who is in control.

// cSimulator's pause state, past the fields Lot.h names. The Wii's three tests of it are
// IsPausedAtAll, IsStopped and IsStalled.
struct SimulatorPauseState {
    u8 pad_0x0[0x5a];
    s16 field_0x5a;      // 0x5a
    u8 pad_0x5c[0x68];
    int field_0xc4;      // 0xc4
    u32 pad_0xc8[2];
    int field_0xd0;      // 0xd0
    int mStalled;        // 0xd4
    int field_0xd8;      // 0xd8
    int field_0xdc;      // 0xdc

    bool IsPausedAtAll() const
    {
        if (field_0xd0 || field_0xd8)
            return true;
        return field_0x5a != 0;
    }
    bool IsStopped() const
    {
        if (field_0xdc)
            return false;
        return field_0xc4 != 0;
    }
    bool IsStalled() const { return mStalled; }
};
inline SimulatorPauseState *PauseState() { return (SimulatorPauseState *)GetSimulator(); }

// Wii: EVec3::LengthSquared.
static inline f32 LengthSquared(const EVec3 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// 1 while the Sim wades. It starts below a height of -1.75 and ends above -1.55, so a Sim at
// the water's edge doesn't flicker between the two. A Sim at the origin, a chimp and a boar
// never change.
int SAnimator2::GetCurrentLocomotionState()
{
    if (LengthSquared(mPos) == 0.0f || mPerson->IsChimp()
        || mPerson->IsBoar())
        return mLocomotionState;
    if (_globals.mEnableUnevenTerrain) {
        switch (mLocomotionState) {
        case 0:
            if (mESim->field_0x484 < -1.75f) {
                field_0x7b8 = 0.0f;
                SpawnWaterParticleEffect();
                return 1;
            }
            break;
        case 1:
            if (mESim->field_0x484 > -1.55f) {
                EndWaterParticleEffect();
                return 0;
            }
            break;
        }
    }
    mPerson->SetPersonData(0x1d, mLocomotionState);
    return mLocomotionState;
}

// Animations stop with the simulator, and while one is loading outside a route.
void SAnimator2::UpdateSetTimeMultiplier()
{
    bool pending = false;
    if (mNumPendingAnims > 0)
        pending = mFollowMode != 1;
    if (!PauseState()->IsPausedAtAll() && !PauseState()->IsStopped() && !PauseState()->IsStalled() && !pending)
        mPlayRate = GetSimulator()->GetSpeedMultiplier();
    else
        mPlayRate = 0.0f;
    mAwareness->SetTimeMultiplier(mPlayRate);
}

// One step towards the current node. A leg shorter than two sixteenths of a tile is skipped.
void SAnimator2::advanceAlongNode(f32 &time)
{
    const FTilePt &node = (*mRoute)[mCurDestNode];
    const FTilePt &last = (*mRoute)[mCurDestNode - 1];
    int x = node.mX - last.mX;
    int y = node.mY - last.mY;
    if (x * x + y * y < 4)
        return;
    if (IsSmoothRouteEnabled())
        UpdateWalkRunStyleForMovingTurns();
    EVec2 destination;
    destination.x = (*mRoute)[mCurDestNode].mX;
    destination.y = (*mRoute)[mCurDestNode].mY;
    moveTowardsDestination(time, destination);
}

// Puts the Sim down on the route's next-to-last tile, or on the route's nearest tile when the
// walk ended early. Follow mode 3 if it can't stand there.
void SAnimator2::endMoveAnimation()
{
    int level = mPerson->GetLevelOutOfLine();
    FTilePt tile;
    int size = mRoute->size();
    if (mCurDestNode >= size - 1) {
        tile.mX = (*mRoute)[size - 2].mX;
        tile.mY = (*mRoute)[size - 2].mY;
    } else {
        tile.mX = (int)(mPos.x + 0.5f);
        tile.mY = (int)(mPos.y + 0.5f);
        mRoute->FindNearestPoint(&tile, mCurDestNode);
    }
    if (!mPerson->CanPlace(tile, level, 0, 0))
        mFollowMode = 3;
    else
        mPerson->Place(tile, level, 0, 0);
    setPersonDirection(mRealDir);
}

// The height of the slot the Sim sits in.
inline f32 SAnimator2::getPersonZInline()
{
    f32 z = 0.0f;
    cXObject *container = mPerson->GetContainer();
    if (container) {
        ObjectSlot *slot = container->GetObjectSlotOutOfLine(mPerson->GetContainedSlotNum());
        z = slot->field_0x20;
    }
    return z;
}

f32 SAnimator2::getPersonZ()
{
    return getPersonZInline();
}

// How far to turn, the short way round; 0 within a ten-thousandth.
f32 SAnimator2::getDeltaDirFromDesiredDir(f32 direction)
{
    return getDeltaDirInline(direction);
}

// Stores a direction in radians as the object's eighth of a turn, variable 1.
void SAnimator2::setPersonDirection(f32 direction)
{
    int eighth = (int)CallFloorf((0.3926991f - direction) * 1.2732395f);
    eighth += 2;
    while (eighth < 0)
        eighth += 8;
    eighth %= 8;
    mPerson->mVars.WriteVar(1, eighth);
}

// Takes the direction back from the object's variable.
void SAnimator2::SetIdleInitialized(bool initialized)
{
    mIdleInitialized = initialized;
    mRealDir = getPersonDirectionInline();
}

inline void SAnimator2::determineWalkRunStyleInline(f32 distance)
{
    UnloadDCOptionalMotionAnims();
    UnloadSMOptionalMotionAnims();
    LoadSMOptionalMotionAnims();
    int style;
    if (mLowMotive && !mPerson->IsPet()) {
        switch (mLowMotive) {
        case 5:
            style = 3;
            break;
        case 9:
            style = 4;
            break;
        default:
            style = 0;
            break;
        }
    } else {
        style = mPerson->mVars[0x11];
    }
    if (style == 0) {
        if (mFollowStage == 2)
            style = 5;
        else
            style = StartAutoRun(distance);
    }
    if (style != mWalkRunStyle) {
        mOldWalkRunStyle = mWalkRunStyle;
        mWalkRunStyle = style;
    }
}

// The middle of a route: the gait for a walk that has started.
inline void SAnimator2::setFollowMiddle()
{
    mFollowStage = 3;
    mAnimFlags &= ~0x5e;
    setMovementVelocityFromAnimation();
}

void SAnimator2::exitAwarenessFollow()
{
    field_0x160 = -10000.0f;
    mSpeed = 0.0f;
    mAnimFlags &= ~0x5e;
    if (mFollowMode == 1) {
        setFollowMiddle();
        determineWalkRunStyleInline(0.0f);
    } else {
        mFollowStage = 0;
        StartDefaultIdle();
    }
}

// Wii: cXPerson::IsInMotiveFailure, inlined on PS2: bit 4 of the neighbor's word 0x2a.
inline bool IsInMotiveFailure(cXPerson *person)
{
    return person->mPersonData[0xc] ? ((u16)person->mNeighbor->mPersonData[0x2a] >> 4) & 1 : 0;
}

// False only for a Sim the player controls that is idle: no route, no failing motive, no
// interaction, and its idle clip finished.
bool SAnimator2::IsSimulatorControlled()
{
    bool controlled = true;
    if (mAnimFlags & 1) {
        if (!IsRouting() && !IsInMotiveFailure(mPerson) && !mPerson->GetCurrentInteractionStackObject()) {
            if (mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x10))
                controlled = false;
        }
    }
    return controlled;
}

void SAnimator2::SetPlayerControl(bool control)
{
    if (control == true)
        mAnimFlags |= 1;
    else
        mAnimFlags &= ~1;
    mESim->mAnimController.SetPlayerControl(control);
    mAwareness->SetPlayerControl(control);
}

// A walk long enough turns into a run (AwarenessAutoRunCheck); the Sim's variable 0x11 says so.
int SAnimator2::StartAutoRun(f32 distance)
{
    mAutoRun = mAwareness->AwarenessAutoRunCheck(distance);
    if (mAutoRun == 1) {
        mPerson->mVars.WriteVar(0x11, 1);
        return 1;
    }
    return 0;
}

// Fades the blended walk or run track out.
void SAnimator2::DetachMonitoredTrack()
{
    mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, 0.0f, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
    mMonitoredTrack = 0;
}

// The angle of a turn of so many eighths, less one eighth past the first so that the rest of
// the turn happens in the clip. 0x11EAA8; the name list calls it getShuffleDirFromDeltaDir,
// which is 0x11E260 and goes the other way.
f32 SAnimator2::getDeltaDirFromShuffleDir(int shuffle)
{
    f32 direction;
    if (shuffle == 0) {
        direction = 0.0f;
    } else {
        f32 eighths = shuffle;
        if (CallFabsf(eighths) > 1.0f) {
            int whole = shuffle + 1;
            if (shuffle > 0)
                whole = shuffle - 1;
            direction = whole * -0.7853982f;
        } else {
            direction = eighths * -0.3926991f;
        }
    }
    return direction;
}

// 2 while the follow goes on, 1 when it has ended and the Sim stands on its tile, 0 when it
// failed.
long SAnimator2::FollowOneStep()
{
    long result = 2;
    mESim->DrawSim(true);
    if (mESim->HasQueuedOperation())
        return 2;
    switch (mFollowMode) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 2;
        break;
    case 2: {
        result = 1;
        FTilePt tile;
        tile.mX = (int)(mPos.x + 0.5f);
        tile.mY = (int)(mPos.y + 0.5f);
        mRoute->FindNearestPoint(&tile, -1);
        int x = getPersonX();
        int y = getPersonY();
        int level = mPerson->GetLevelOutOfLine();
        if (!mPerson->CanPlace(tile, level, 0, 0)) {
            tile.mX = x;
            tile.mY = y;
            result = 0;
            SnapToGrid();
        }
        mPerson->Place(tile, level, 0, 0);
        setPersonDirection(mRealDir);
        break;
    }
    default:
        result = 0;
        break;
    }
    return result;
}

// Wii: a function, inlined on PS2. Gives the Sim's gait variable back.
inline void SAnimator2::EndAutoRun()
{
    if (mAutoRun == 1) {
        mPerson->mVars.WriteVar(0x11, 0);
        mAutoRun = 0;
    }
}

// 0 if the route was still being followed.
int SAnimator2::EndFollow()
{
    int done = 1;
    mAnimating = 0;
    mPortalModeDone = 0;
    mPortalState = 0;
    if (!(mESim->mAnimController.ExecutingFlags() & 0x21))
        StartDefaultIdle();
    if (!(mAnimFlags & 0x10000000) && mMonitoredTrack)
        DetachMonitoredTrack();
    if (mFollowMode == 1)
        done = 0;
    if (mFollowStage != 5)
        setFollowDone();
    mFollowMode = 0;
    mESim->mAnimController.BlendAllOutgoingTracks(0.0f, 0.1f, false);
    UnloadSMOptionalMotionAnims();
    EndAutoRun();
    return done;
}

// The end of a follow.
void SAnimator2::setFollowDone()
{
    mAnimFlags = (mAnimFlags & ~0x5e) | 0x20;
    mFollowStage = 5;
    field_0x6c4 = 1;
    mSpeed = 0.0f;
    if (mMonitoredTrack) {
        mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, mSpeed, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
        mMonitoredTrack = 0;
    }
}

// The lowest of six motives, when it is under the limit: its idle replaces the usual one.
int SAnimator2::shouldUseLowMotiveIdle()
{
    if (mPerson->IsCarryingDCObject())
        return 0;
    if (mAnimFlags & 0x8000000)
        return 0;
    if (mLocomotionState == 1)
        return 0;
    if (mPerson->IsChimp() || mPerson->IsBoar())
        return 0;
    f32 low = MiscTweakTool::kLowMotiveValue;
    int motive = 5;
    f32 value = mPerson->GetMotive(5);
    if (mPerson->GetMotive(9) < value) {
        motive = 9;
        value = mPerson->GetMotive(9);
    }
    if (mPerson->GetMotive(7) < value) {
        motive = 7;
        value = mPerson->GetMotive(7);
    }
    if (mPerson->GetMotive(8) < value) {
        motive = 8;
        value = mPerson->GetMotive(8);
    }
    if (mPerson->GetMotive(14) < value) {
        motive = 14;
        value = mPerson->GetMotive(14);
    }
    if (mPerson->GetMotive(15) < value) {
        motive = 15;
        value = mPerson->GetMotive(15);
    }
    if (value >= low)
        motive = 0;
    return motive;
}

// Wii: s_wallPartArray is a vector<EIWallPart *>, reserved once for all animators.
void SAnimator2::InitStaticAnimationElements()
{
    s_bwallArrayDirty = 1;
    s_wallPartArray.reserve(0xc0);
}

// Wii: IsIKEnabled, whether any limb's inverse kinematics is on.
inline bool SAnimator2::IsIKEnabledInline()
{
    for (u8 i = 0; i < 4; i++) {
        if (mIKData[i]->mEnabled)
            return true;
    }
    return false;
}

// Wii: GetOffSetForSocialMode: the offset of the Sim this one is interacting with, while the
// clip holds limbs in place. False when there is none.
inline bool SAnimator2::GetOffSetForSocialMode(f32 &offset)
{
    bool found = false;
    offset = 0.0f;
    if (!IsIKEnabledInline())
        return found;
    cXObject *object = mPerson->GetCurrentAction()->GetIconObject();
    if (object) {
        cXPerson *person = object->GetPerson();
        if (person) {
            SAnimator2 *animator = (SAnimator2 *)person->mAnimator;
            animator->UpdateRaycastElevations();
            offset = animator->ComputeOffset();
            found = true;
        }
    }
    return found;
}

// How far the ground lifts or lowers the Sim; the lower of the two Sims' in an interaction.
f32 SAnimator2::GetSimTerrainOffset()
{
    f32 other = 0.0f;
    f32 offset = ComputeOffset();
    if (GetOffSetForSocialMode(other))
        return offset <? other;
    return offset;
}

// Picks the animation state: from the stage of a follow, or from what the person is doing.
inline void SAnimator2::setAnimationStateInline()
{
    int state = mAnimState;
    if (mFollowStage >= 6) {
        switch (mFollowStage) {
        case 6:
            state = 15;
            break;
        case 7:
            state = 16;
            break;
        case 8:
            state = 17;
            break;
        }
    } else if (mFollowMode == 1) {
        if (mPerson->IsChimp() && IsPlayingSittingAnim()) {
            mDesiredAnimState = 18;
            state = 18;
        } else if (mFollowStage == 3) {
            state = 1;
        } else if (mFollowStage == 1) {
            state = 2;
        } else if (mFollowStage == 2) {
            state = 4;
        } else if (mFollowStage == 4 || (mFollowStage == 5 && mRealDir != getPersonDirectionInline())) {
            state = 3;
        }
    } else if (state == 10) {
        int idle = mPerson->GetIdleState();
        if (idle == 1 || idle == 2) {
            mDesiredAnimState = 9;
            mAnimState = 9;
            mPerson->SetIdlePlayerSimAutonomous();
        }
    } else if (!IsSimulatorControlled()) {
        if (mPerson->mVars[2] == 0) {
            if (state < 9)
                state = 9;
        } else {
            state = 8;
        }
    } else if (!(mESim->mAnimController.ExecutingFlags() & 0x20000) ||
               (mESim->mAnimController.ExecutingFlags() & 1)) {
        state = 0;
    } else if (mESim->mAnimController.ExecutingFlags() & 0x20) {
        state = 7;
    } else {
        state = 5;
    }
    if (mAnimState != state) {
        CheckOptionalMotionAnimStatusOnStateChange((eAnimState)state);
        mAnimState = state;
    }
}

void SAnimator2::setAnimationState()
{
    setAnimationStateInline();
}

// Runs the handler of the animation state the Sim is in, then puts the Sim where it stands: on
// the ground under it, or on the surface of the water.
void SAnimator2::updateRenderAnimation()
{
    setAnimationStateInline();
    switch (mAnimState) {
    case 18:
        handleSitToIdleAnimation();
        break;
    case 1:
        stopIdleOverlay();
        handleWalkRunAnimation();
        break;
    case 4:
        stopIdleOverlay();
        handleSidestepAnimation();
        break;
    case 5:
    case 6:
        stopIdleOverlay();
        break;
    case 7:
        handleSkillIdleAnimation();
        break;
    case 0:
    case 8:
    case 9:
        handleIdleAnimation();
        break;
    case 10:
        stopIdleOverlay();
        handleImpatientIdleAnimation();
        break;
    case 11:
        stopIdleOverlay();
        handleRunStopAnimation();
        break;
    case 2:
    case 3:
    case 12:
    case 15:
    case 17:
        stopIdleOverlay();
        handleTurnAnimation();
        break;
    case 13:
    case 14:
        stopIdleOverlay();
        handleFreeMoveWalkRunAnimation();
        break;
    case 16:
        stopIdleOverlay();
        break;
    }
    handleMoodAnimations();
    if (mPendingAnimID)
        return;
    if (mSnapToGrid) {
        mSnapToGrid = 0;
        int x = mPerson->mTileX;
        int y = mPerson->mTileY;
        f32 z = getPersonZInline();
        mPos.x = x;
        mPos.z = z;
        mPos.y = y;
    }
    f32 elevation = 0.0f;
    if (_globals.mEnableUnevenTerrain) {
        UpdateRaycastElevations();
        EVec3 pos;
        f32 ground;
        convertAnimationFormatToEngineFormat(mPos, pos);
        pos.z = mRenderPos.z * 0.0625f;
        if (ERLevel::FindOuterLotIntersectionDown(pos, 1000.0f, ground, mESim->GetLastHit())) {
            if (!_globals.mDisableAdditionalRaycasting && _globals.mEnableIK)
                elevation = GetSimTerrainOffset();
            else
                elevation = 16.0f * ground;
            mESim->GetXOb()->SetElevation(elevation);
        }
    }
    mRenderPos.x = mPos.x;
    mRenderPos.y = mPos.y;
    mRenderPos.z = mPos.z + elevation;
    cXObject *container = mPerson->GetContainer();
    if (container && container->WaterSurfacePlacement())
        mRenderPos.z = 0.0f;
    mAwareness->handleAwarenessAnimations(mAnimState);
    if (mESim->mModelLoaded)
        positionCharacter(0);
    updateParticles();
}

// cXPerson.h declares the animator by this name for the simulator's calls.
f32 PersonAnimator::getPersonDirection()
{
    return ((SAnimator2 *)this)->getPersonDirectionInline();
}

void SAnimator2::BeginFollow(f32 distance)
{
    if (mPendingAnimID) {
        _animman.DelRefAsync(mPendingAnimID, 1);
        mPendingAnimID = 0;
        mNumPendingAnims--;
    }
    mESim->DrawSim(true);
    UpdatePortalMode();
    mRealDir = getPersonDirectionInline();
    setFirstFollowMode((eFollowMode)1);
    determineWalkRunStyleInline(distance);
    int x = getPersonX();
    int y = getPersonY();
    f32 z = getPersonZ();
    mPos.x = x;
    mPos.z = z;
    mPos.y = y;
    mSnapToGrid = 0;
    mCurDestNode = 0;
    if ((*mRoute)[0].mX == (*mRoute)[1].mX && (*mRoute)[0].mY == (*mRoute)[1].mY)
        mMinMovementIndex = 1;
    else
        mMinMovementIndex = 0;
    if (IsSmoothRouteEnabled())
        mSmoothRoute->SmoothRouteList(mRoute);
}

inline int SAnimator2::followMoveToTurnUpdate(f32 &desired, f32 &delta, f32 time)
{
    if (!(mAnimFlags & 0x40)) {
        initShuffleRotation(delta);
        if (CallFabsf(delta) > 0.1f)
            setAnimationState();
    }
    return rotateAnimation(time, desired, delta);
}

inline int SAnimator2::followStandToTurnUpdate(f32 &desired, f32 &delta, f32 time)
{
    int done = 1;
    if (0.0f != delta) {
        if (!(mAnimFlags & 0x40))
            initShuffleRotation(delta);
        done = rotateAnimation(time, desired, delta);
    }
    return done;
}

// Turning to look at something and back: stage 6 turns to it, 7 plays the clip, 8 turns back.
void SAnimator2::awarenessMove()
{
    int done = 0;
    f32 time = _dt * mPlayRate * mPauseMultiplier;
    f32 delta;
    do {
        switch (mFollowStage) {
        case 6:
            if (0.0f == (delta = getDeltaDirFromDesiredDir(field_0x160))) {
                done = 1;
                mRealDir = field_0x160;
            } else {
                done = followMoveToTurnUpdate(field_0x160, delta, time);
            }
            if (done == 1)
                setAwarenessFollowMiddle();
            break;
        case 7:
            done = 0;
            if (mAwareness->GetAwarenessAction() == 3) {
                if (mAwareness->IsMemoryAwarenessAnimPending()) {
                    StartDefaultIdle();
                    break;
                }
                if (!mAwareness->IsMemoryAwarenessAnimDone())
                    break;
            }
            setAwarenessFollowEnd();
            done = 1;
            break;
        case 8:
            if (0.0f == (delta = getDeltaDirFromDesiredDir(field_0x160))) {
                done = 1;
                mRealDir = field_0x160;
            } else {
                done = followStandToTurnUpdate(field_0x160, delta, time);
            }
            if (done == 1) {
                exitAwarenessFollow();
                done = 0;
            }
            break;
        }
    } while (done == 1);
    FTilePt tile;
    int level = mPerson->GetLevelOutOfLine();
    tile.mX = (int)(mPos.x + 0.5f);
    tile.mY = (int)(mPos.y + 0.5f);
    if (mPerson->CanPlace(tile, level, 0, 0))
        mPerson->Place(tile, level, 0, 0);
    setPersonDirection(mRealDir);
}

// How fast and how sharply a walking Sim turns towards the next node of its route, so that its
// path is an arc from where it stands to the node.
void SAnimator2::SetMovingTurnRate(int count, f32 turn)
{
    if (CallFabsf(turn) < 0.05f)
        return;
    EVec2 offset(0.0f, 0.0f);
    offset.x = (*mRoute)[mCurDestNode].mX - mPos.x;
    offset.y = (*mRoute)[mCurDestNode].mY - mPos.y;
    if (MagnitudeSquared(offset) < 4.0f) {
        mSmoothTurnRate = 100.0f * 6.2831855f;
        mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x10000, 0.0001f);
        return;
    }
    f32 radius;
    f32 chord = 1.0f - cosf(2.0f * turn);
    if (chord > 0.01f) {
        radius = Magnitude(offset) / fastsqrtf(2.0f * chord);
    } else {
        mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x10000, 0.0001f);
        mSmoothTurnRate = 6.2831855f;
        return;
    }
    bool mirrored = turn > 0.0f;
    mESim->mAnimController.UpdateMirrorForTrack((eTrackFlags)0x10000, mirrored);
    if (mESim->mAnimController.ExecutingFlags() & 0x20000000) {
        if (!mirrored)
            mESim->mAnimController.UpdateTrackPhaseLockOffset((eTrackFlags)0x10000, 0.5f);
        else
            mESim->mAnimController.UpdateTrackPhaseLockOffset((eTrackFlags)0x10000, 0.0f);
    } else {
        if (mirrored)
            mESim->mAnimController.UpdateTrackPhaseLockOffset((eTrackFlags)0x10000, 0.5f);
        else
            mESim->mAnimController.UpdateTrackPhaseLockOffset((eTrackFlags)0x10000, 0.0f);
    }
    f32 velocity = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle);
    f32 rate;
    if (mSpeed > velocity)
        rate = mSpeed / radius;
    else
        rate = velocity / radius;
    rate *= GetTrackScaleVelocityFactor();
    f32 slowest = 3.1415927f;
    if (rate > 6.2831855f)
        mSmoothTurnRate = 100.0f * rate;
    else if (rate < slowest)
        mSmoothTurnRate = 1.25f * slowest;
    else
        mSmoothTurnRate = slowest + 2.0f * rate;
    f32 circle = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle) / mSmoothTurnRate;
    f32 least = 16.0f * GetMinWalkTurnRadius();
    f32 intensity = least / (6.2831855f * circle);
    mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x10000, intensity);
}

// How fast the Sim moves in the walk or run clip of its style: the distance its root travels over
// the clip, measured once a clip.
void SAnimator2::setMovementVelocityFromAnimation()
{
    EVec3 trans;
    EACTrack track;
    f32 *velocity;
    u32 flag;
    if (mLocomotionState == 0) {
        if (mWalkRunStyle == 3) {
            velocity = &mClipVelocity[5];
            flag = 4;
        } else if (mWalkRunStyle == 4) {
            velocity = &mClipVelocity[6];
            flag = 8;
        } else if (mWalkRunStyle == 1 || mWalkRunStyle == 9 || mWalkRunStyle == 2) {
            velocity = &mClipVelocity[1];
            flag = 2;
        } else {
            velocity = &mClipVelocity[0];
            flag = 1;
        }
    } else {
        if (mWalkRunStyle == 1 || mWalkRunStyle == 9 || mWalkRunStyle == 2) {
            velocity = &mClipVelocity[3];
            flag = 0x10000000;
        } else {
            velocity = &mClipVelocity[2];
            flag = 0x8000000;
        }
    }
    if (!(mMeasuredClips & flag)) {
        const AnimRef *ref;
        bool scaled;
        getWalkRunSkillID(ref, scaled);
        ERAnim *anim = (ERAnim *)_animman.AddRef(ref->mId, 0, 0);
        if (anim) {
            f32 duration = getAnimDuration(anim);
            duration = duration * ((f32)(anim->field_0x18 - 2) / (f32)(anim->field_0x18 - 1));
            if (0.0f != duration) {
                track.mAnim = anim;
                mESim->mAnimController.CreateStreams(&track);
                EACTrackNodeStreams *streams = track.mStreams;
                int index = anim->mNodes[1].field_0xc;
                streams++;
                if (index != 0) {
                    if (index > 0)
                        trans = *(EVec3 *)&anim->field_0x50[index];
                    else
                        trans = streams->field_0x8->GetFrame(anim->field_0x18 - 2);
                    f32 distance = trans.y;
                    if (distance > kMinWalkAnimDistance) {
                        distance *= 16.0f;
                        *velocity = distance / duration;
                    }
                }
                mESim->mAnimController.DestroyStreams(&track);
                track.mAnim = 0;
            } else {
                _animman.DelRef(anim, 1);
            }
            mMeasuredClips |= flag;
        }
    }
}

// Moves a sidestepping Sim towards the next node, and takes the time that took from `time`.
void SAnimator2::sidestepAlongNode(f32 &time)
{
    EVec2 node;
    f32 speed = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle);
    speed *= GetTrackScaleVelocityFactor();
    EVec2 offset;
    node.x = (*mRoute)[mCurDestNode].mX;
    node.y = (*mRoute)[mCurDestNode].mY;
    offset.x = node.x - mPos.x;
    offset.y = node.y - mPos.y;
    f32 distance = offset.x * offset.x + offset.y * offset.y;
    distance = fastsqrtf(distance);
    if (distance < 0.0001f) {
        mPos.x = node.x;
        mPos.y = node.y;
        return;
    }
    offset /= distance;
    f32 step = speed * time;
    if (step > distance && step > 0.0f) {
        time *= (step - distance) / step;
        mPos.x = node.x;
        mPos.y = node.y;
    } else {
        time = 0.0f;
        EVec2 move(0.0f, 0.0f);
        move = offset * step;
        mPos.x += move.x;
        mPos.y += move.y;
    }
}

// Wii: GetWalkRunIntensityRatio. Where the speed lies between a walk and a run, 0 to 1.
inline f32 SAnimator2::GetWalkRunIntensityRatio()
{
    f32 run = GetMovementVelocityFromStyle((eWalkRunStyle)1) * GetTrackScaleVelocityFactor();
    f32 walk = GetMovementVelocityFromStyle((eWalkRunStyle)0) * GetTrackScaleVelocityFactor();
    f32 range = run - walk;
    return (mSpeed - walk) / range;
}
void SAnimator2::UpdateWalkRunMonitoredTrackOutOfLine(f32 intensity)
{
    if (intensity >= 0.0001f) {
        mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, intensity, false);
    } else {
        mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, 0.0f, false);
        mMonitoredTrack = 0;
    }
}
void SAnimator2::UpdateWalkRunStyleForMovingTurns()
{
    if (mMonitoredTrack && (mMonitoredTrack->mFlags & 2)) {
        f32 ratio = GetWalkRunIntensityRatio();
        switch (mWalkRunStyle) {
        case 0:
            UpdateWalkRunMonitoredTrackOutOfLine(ratio);
            break;
        case 1:
            UpdateWalkRunMonitoredTrackOutOfLine(1.0f - ratio);
            break;
        }
    }
    if ((u32)mWalkRunStyle <= 1)
        UpdateWalkRunAnimation();
}

// Runs on the middle of a long leg and walks near its ends, where the Sim has to stop.
void SAnimator2::UpdateWalkRunAnimation()
{
    int x = (int)mPos.x - (*mRoute)[mCurDestNode - 1].mX;
    int y = (int)mPos.y - (*mRoute)[mCurDestNode - 1].mY;
    int nextX = (int)mPos.x - (*mRoute)[mCurDestNode].mX;
    int nextY = (int)mPos.y - (*mRoute)[mCurDestNode].mY;
    f32 walked = (f32)(x * x) + (f32)(y * y);
    walked = fastsqrtf(walked);
    f32 left = (f32)(nextX * nextX) + (f32)(nextY * nextY);
    left = fastsqrtf(left);
    if (walked > GetWalkToRunDistance()) {
        f32 limit = GetRunToWalkDistance();
        if (left > limit) {
            mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x10000, 0.0001f);
            int style = mPerson->GetData(0x11);
            if (mWalkRunStyle != style) {
                mWalkRunStyle = style;
                mAnimFlags = (mAnimFlags & ~2) | 0x40000000;
            }
        }
        bool stop;
        if (mCurDestNode >= (int)mRoute->size() - 2)
            stop = true;
        else
            stop = !mSmoothRoute->SmoothThisSegment(mCurDestNode - 1);
        if (!stop) {
            int legX = (*mRoute)[mCurDestNode + 1].mX - (*mRoute)[mCurDestNode].mX;
            int legY = (*mRoute)[mCurDestNode + 1].mY - (*mRoute)[mCurDestNode].mY;
            if (fastsqrtf((f32)(legX * legX) + (f32)(legY * legY)) < limit)
                stop = true;
        }
        if (stop && left < limit && mWalkRunStyle != 0) {
            mWalkRunStyle = 0;
            mAnimFlags = (mAnimFlags & ~2) | 0x40000000;
        }
    }
}

// Wii: getUseSpeed. Speeds up from a stand, and slows down for the end of the route.
inline f32 SAnimator2::getUseSpeed(f32 speed, f32 stopTime, f32 distance, f32 time)
{
    f32 decel = -speed / stopTime;
    f32 stopDistance = decel * (0.5f * stopTime) * stopTime + speed * stopTime;
    f32 use = mSpeed;
    if (distance < stopDistance && mCurDestNode >= (int)mRoute->size() - 2) {
        if (mPerson->GetData(9) == 0) {
            use = speed + (-speed + fastsqrtf(speed * speed + 2.0f * decel * (stopDistance - distance)));
            use *= 1.001f;
        } else {
            f32 ratio = fastsqrtf(distance / stopDistance);
            if (ratio < 0.3f)
                ratio = 0.3f;
            if (mPortalState == 1)
                use = speed;
            else
                use = ratio * speed;
        }
    } else if (use > speed) {
        use = mSpeed + decel * (time * 0.5f);
        if (use < speed)
            use = speed;
        return use;
    } else {
        use = mSpeed + -decel * time;
    }
    if (use > speed)
        use = speed;
    return use;
}

// Wii: EnableWalkFade.
inline void SAnimator2::EnableWalkFade(u32 &flags, f32 distance, f32 speed, f32 time)
{
    int last = (int)mRoute->size() - 2;
    if (mCurDestNode < last) {
        flags &= ~8;
    } else if (mCurDestNode > last) {
        if (mPortalState != 1 && IsSmoothRouteEnabled())
            flags |= 8;
    } else {
        f32 decel = -speed / time;
        f32 fade = time * time * decel * 0.5f + speed * time;
        if (distance / fade < 1.0f) {
            if (mPortalState != 1 && IsSmoothRouteEnabled())
                flags |= 8;
        } else {
            flags &= ~8;
        }
    }
}

void SAnimator2::moveTowardsDestination(f32 &time, EVec2 &destination)
{
    f32 speed = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle);
    speed *= GetTrackScaleVelocityFactor();
    EVec2 offset;
    offset.x = destination.x - mPos.x;
    offset.y = destination.y - mPos.y;
    f32 distance = offset.x * offset.x + offset.y * offset.y;
    distance = fastsqrtf(distance);
    if (distance < 0.0001f) {
        if (mMonitoredTrack)
            DetachMonitoredTrackInline();
        mAnimFlags &= ~8;
        mSpeedRatio = 0.0f;
        return;
    }
    offset /= distance;
    f32 stopTime;
    f32 fadeTime;
    if (mWalkRunStyle == 1)
        stopTime = 1.0f;
    else if (mWalkRunStyle == 2)
        stopTime = 0.3f;
    else
        stopTime = 0.1f;
    if (0.0f != mPlayRate) {
        f32 rate = mPlayRate * mPauseMultiplier;
        fadeTime = 0.1f / rate;
        stopTime = stopTime / rate;
    } else {
        stopTime = 1e12f;
        fadeTime = stopTime;
    }
    f32 use = getUseSpeed(speed, stopTime, distance, time);
    EnableWalkFade(mAnimFlags, distance, speed, fadeTime);
    mSpeed = use;
    f32 step = use * time;
    if (step > distance && step > 0.0f) {
        time *= (step - distance) / step;
        mPos.x = destination.x;
        mPos.y = destination.y;
    } else {
        time = 0.0f;
        EVec2 move(0.0f, 0.0f);
        if (!IsSmoothRouteEnabled() || (mAnimFlags & 0x20000000)) {
            move = offset * step;
        } else {
            move.x = cosf(mRealDir) * step;
            move.y = sinf(-mRealDir) * step;
        }
        mPos.x += move.x;
        mPos.y += move.y;
    }
    mSpeedRatio = use / speed;
    if (mFollowStage != 3)
        mSpeedRatio = 0.0f;
}

// Wii: setRotationRateFromShuffleDir. How long the turning clip lasts, measured once a clip; both
// directions of a turn count as measured.
inline f32 SAnimator2::setRotationRateFromShuffleDir(int shuffle, f32 delta)
{
    f32 angle = CallFabsf(delta);
    int flying = 0;
    if (mAnimState != 1 && ((mESim->mAnimController.ExecutingFlags() & 0x21) || (mESim->mAnimController.ExecutingFlags() & 4)))
        flying = 1;
    u32 bit = 1 << (shuffle + 8 + (flying ? 0 : 11));
    int index = shuffle + 5;
    int row = flying ^ 1;
    if (!(mMeasuredClips & bit)) {
        const AnimRef *ref;
        bool flipped;
        bool mirrored;
        getTurnSkillID(ref, shuffle, flipped, mirrored);
        ERAnim *anim = (ERAnim *)_animman.AddRef(ref->mId, 0, 0);
        if (anim) {
            f32 duration = getAnimDuration(anim);
            if (0.0f != duration) {
                mTurnTimes[row][-shuffle + 5] = mTurnTimes[row][index] = duration;
            }
            _animman.DelRef(anim, 1);
        }
        mMeasuredClips |= bit;
        mMeasuredClips |= 1 << (-shuffle + 8 + (flying ? 0 : 11));
    }
    mTurnRate = angle / mTurnTimes[row][index];
    if (row == 1 && mPerson->IsPet())
        mTurnRate = 6.2831855f;
    if (mTurnRate < 0.3926991f)
        mTurnRate = 0.3926991f;
    return mTurnTimes[row][index];
}

void SAnimator2::initShuffleRotation(f32 delta)
{
    mAnimFlags |= 0x40;
    int shuffle = getShuffleDirFromDeltaDir(delta);
    field_0x1c4 = shuffle;
    f32 time = setRotationRateFromShuffleDir(shuffle, delta);
    field_0xd0 = 0.0f;
    if (time > field_0xd0) {
        field_0xd0 = (delta - getDeltaDirFromShuffleDir(field_0x1c4)) / time;
    }
    mAnimFlags &= ~0x10;
    mTurnStartDir = mRealDir;
}

// The turn in eighths of a circle, -4 to 4, that leaves the least to turn.
int SAnimator2::getShuffleDirFromDeltaDir(f32 delta)
{
    int shuffle = (int)(delta * -1.2732395f);
    if (shuffle == 4 || shuffle == -4) {
        if (delta < 0.0f)
            shuffle++;
        else
            shuffle--;
    } else if (0.0f != delta) {
        int half = (int)(delta * -2.546479f);
        if (half != 0)
            shuffle += half > 0 ? 1 : -1;
        if (delta < 0.0f)
            shuffle++;
        else
            shuffle--;
    }
    return shuffle;
}

f32 SAnimator2::getDesiredDir()
{
    return getDesiredDirInline();
}

inline void SAnimator2::updateDesiredAndDeltaDir(f32 &desired, f32 &delta)
{
    desired = getDesiredDir();
    delta = getDeltaDirFromDesiredDir(desired);
}

inline int SAnimator2::followMiddleUpdate(f32 &desired, f32 &delta, f32 time)
{
    int done = 0;
    int count = mRoute->size();
    while (time > 0.0f && mCurDestNode < count - 1) {
        if (mCurDestNode > mMinMovementIndex)
            advanceAlongNode(time);
        if (CallFabsf(delta) < 0.3926991f)
            mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x10000, 0.0001f);
        if (time > 0.0f) {
            mCurDestNode++;
            desired = getDesiredDir();
            delta = getDeltaDirFromDesiredDir(desired);
            SetMovingTurnRate(count, delta);
        }
    }
    if (mCurDestNode >= count - 1)
        done = 1;
    return done;
}

inline int SAnimator2::followDoneUpdate(f32 &desired, f32 &delta, f32 time)
{
    int done;
    if (delta > 0.01f) {
        if (!(mAnimFlags & 0x40))
            initShuffleRotation(delta);
        done = rotateAnimation(time, desired, delta);
    } else {
        mRealDir = desired;
        done = 1;
    }
    return done;
}

// The end of a route: the last turn.
inline void SAnimator2::setFollowEnd()
{
    mTurnStartDir = mRealDir;
    mFollowStage = 4;
    mAnimFlags &= ~0x5e;
    mSpeed = 0.0f;
    if (mMonitoredTrack) {
        mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, mSpeed, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
        mMonitoredTrack = 0;
    }
}

inline void SAnimator2::setFollowDoneInline()
{
    mAnimFlags = (mAnimFlags & ~0x5e) | 0x20;
    mFollowStage = 5;
    field_0x6c4 = 1;
    mSpeed = 0.0f;
    if (mMonitoredTrack) {
        mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, mSpeed, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
        mMonitoredTrack = 0;
    }
}

// Walks a route: stage 1 turns to its start, 2 steps sideways, 3 walks, 4 turns at the end and
// 5 settles on one of the eight directions. A stage that is done goes on to the next at once.
void SAnimator2::moveAnimation()
{
    int done = 0;
    bool turned = false;
    f32 time = _dt * mPlayRate * mPauseMultiplier;
    int count = mRoute->size();
    if (mCurDestNode == 0 && mMinMovementIndex > 0 && mPortalState == 0 && count == 3) {
        mCurDestNode = 2;
        setFollowEnd();
    }
    f32 desired;
    f32 delta;
    updateDesiredAndDeltaDir(desired, delta);
    do {
        switch (mFollowStage) {
        case 1:
            UpdatePortalMode();
            if (mPortalState == 2) {
                done = 1;
            } else if (0.0f == delta) {
                done = 1;
                mRealDir = desired;
            } else {
                done = followStandToTurnUpdate(desired, delta, time);
                turned = true;
            }
            if (done == 1) {
                updateDesiredAndDeltaDir(desired, delta);
                setFollowMiddle();
            }
            break;
        case 2:
            done = followSidestepUpdate(desired, delta, time);
            if (done == 1) {
                updateDesiredAndDeltaDir(desired, delta);
                setFollowEnd();
            }
            break;
        case 3:
            mPortalModeDone = 0;
            if (mPortalState == 2)
                mPortalState = 0;
            done = followMiddleUpdate(desired, delta, time);
            if (!turned) {
                if (0.0f != delta)
                    rotateAnimation(time, desired, delta);
                else
                    mRealDir = desired;
                updateDesiredAndDeltaDir(desired, delta);
            }
            if (turned == true)
                done = 0;
            if (done == 1) {
                setFollowEnd();
                updateDesiredAndDeltaDir(desired, delta);
            }
            break;
        case 4:
            if (0.0f == delta) {
                done = 1;
                mRealDir = desired;
            } else {
                done = followMoveToTurnUpdate(desired, delta, time);
            }
            if (done == 1)
                setFollowDoneInline();
            break;
        case 5:
            desired = getPersonDirectionInline();
            delta = getDeltaDirFromDesiredDir(desired);
            if (0.0f == delta) {
                done = 1;
                mRealDir = desired;
            } else {
                done = followDoneUpdate(desired, delta, time);
            }
            if (done == 1)
                done = endFollowDone();
            break;
        }
    } while (done == 1);
    endMoveAnimation();
}

#ifdef NON_MATCHING
// All 218 words are the game's but one: the nop between c.le.s and bc1t in the second turn's last
// loop. The assembler adds that nop itself, but asm_filter.py hides the branch of a loop this
// short from it, and the loop already has the six instructions the filter pads to.
// Turns the Sim towards a direction; 1 when it faces it. Wading, the turning clip does it.
int SAnimator2::rotateAnimation(f32 time, f32 desired, f32 delta)
{
    int done;
    if (mLocomotionState == 0) {
        done = 0;
        f32 step = time * GetTurnRate();
        if (step >= CallFabsf(delta)) {
            mRealDir = desired;
            setPersonDirection(desired);
            done = 1;
        } else {
            mRealDir += SignOf(delta) * step;
            while (mRealDir > 3.1415927f)
                mRealDir -= 6.2831855f;
            while (mRealDir <= -3.1415927f)
                mRealDir += 6.2831855f;
        }
        if (mPlayRate * mPauseMultiplier >= 2.0f) {
            mRealDir = desired;
            setPersonDirection(desired);
            done = 1;
        }
        return done;
    } else if (mLocomotionState == 1) {
        done = 0;
        if ((mAnimState != 2 && mAnimState != 3) || mPortalState) {
            f32 step = time * GetTurnRate();
            if (step >= CallFabsf(delta)) {
                mRealDir = desired;
                setPersonDirection(desired);
                done = 1;
            } else {
                mRealDir += SignOf(delta) * step;
                while (mRealDir > 3.1415927f)
                    mRealDir -= 6.2831855f;
                while (mRealDir <= -3.1415927f)
                    mRealDir += 6.2831855f;
            }
        } else if (GetAnimControllerOutOfLine()->ExecutingFlags() & 0xc) {
            if (GetAnimControllerOutOfLine()->IsTrackAnimComplete((eTrackFlags)0xc)) {
                done = 1;
                mRealDir = desired;
                if (mAnimState == 3)
                    setPersonDirection(desired);
            }
            field_0x6c4 = 1;
        }
        if (mPlayRate * mPauseMultiplier >= 2.0f) {
            mRealDir = desired;
            setPersonDirection(desired);
            done = 1;
        }
        return done;
    }
    return 0;
}
#endif

EAnimController *SAnimator2::GetAnimControllerOutOfLine() const
{
    return &mESim->mAnimController;
}

// The Sim turns back to its route, or to where it faces outside one.
void SAnimator2::setAwarenessFollowEnd()
{
    setAwarenessFollowEndInline();
}

// The facing to draw: while a turning clip plays, the share of the turn its frames have made.
f32 SAnimator2::GetZRotation()
{
    if (mLocomotionState == 0)
        return mRealDir;
    if (mLocomotionState == 1) {
        if (mAnimState == 2 || mAnimState == 3 || mAnimState == 12) {
            if (GetAnimController()->ExecutingFlags() & 0xc) {
                return mTurnStartDir + field_0xd0 * (GetAnimController()->GetTrackFrame((eTrackFlags)0xc) * 0.033333333f);
            }
            mAnimFlags &= ~0x10;
            return mTurnStartDir;
        }
        if ((mAnimFlags & 4) || (mAnimFlags & 0x10000000)) {
            f32 ratio = 0.0f;
            f32 start = mTurnStartDir;
            f32 direction;
            if (mAnimFlags & 0x10000000) {
                if (mMonitoredTrack && (mMonitoredTrack->mFlags & 0xc)) {
                    start += field_0xd0 * mMonitoredTrack->mFrame / mMonitoredTrack->field_0x0;
                    ratio = 1.0f - mMonitoredTrack->mIntensity;
                }
            } else {
                ratio = mSpeedRatio;
            }
            if (fabsf(start - mRealDir) > 3.1415927f) {
                if (start < 0.0f)
                    direction = start * (1.0f - ratio) + (mRealDir + -6.2831855f) * ratio;
                else
                    direction = start * (1.0f - ratio) + (mRealDir + 6.2831855f) * ratio;
            } else {
                direction = start * (1.0f - ratio) + mRealDir * ratio;
            }
            while (direction < -3.1415927f)
                direction += 6.2831855f;
            while (direction > 3.1415927f)
                direction -= 6.2831855f;
            return direction;
        }
        return mRealDir;
    }
    return mRealDir;
}
