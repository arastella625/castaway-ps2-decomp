#include "game/animation/SAnimator2.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EACNodeState.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EAnimManager.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERCharacter.h"
#include "engine/resource/ERModel.h"
#include "game/level/EResourceManager.h"
#include "base/core/ERotDecomp.h"
#include "base/core/EVec3Decomp.h"
#include "base/core/EVisInfoDecomp.h"
#include "base/core/ScalarDecomp.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "common/EVec2.h"
#include "common/EVec3Length.h"
#include "engine/utility/EFrameAllocGroup.h"

extern u32 _framecount; // 0x49FDB8
extern EVec3 gZeroVec3; // 0x57B120
extern f32 _dt;         // 0x49FDC4
extern f32 kEACDefaultBlendTime;  // 0x49FE30  Wii's name
extern f32 kBlendZRotationCutoff; // 0x57B644  Wii's name
extern "C" void *memcpy(void *, const void *, unsigned int);
extern int _evenodd;    // 0x49FDB4  the frame's lowest bit
extern "C" void *memset(void *, int, unsigned int);

// Scratch poses, three sets: 0 for the overlay tracks and 2 for statically blended ones. A set has
// room for 128 nodes and 24 morph weights.
extern EACNodeState tempNodeStates[3][128]; // 0x57B650
extern f32 tempMorphWeightStates[3][24];    // 0x581DF0

// The skeleton is an ERCharacter: the header's NodeInfo is its node count alone.
static inline ERCharacter *Character(const EAnimController *controller)
{
    return (ERCharacter *)controller->mNodeInfo.Ptr();
}

// The track a flag stands for, or -1: 0x100 to 0x10000 are the overlay tracks. Name ours.
static inline int OverlayTrackIndex(const EAnimController *controller, eTrackFlags flags)
{
    switch ((int)flags) {
    case 0x100:
        return controller->mFirstOverlayTrack;
    case 0x200:
        return controller->mFirstOverlayTrack + 1;
    case 0x400:
        return controller->mFirstOverlayTrack + 2;
    case 0x800:
        return controller->mFirstOverlayTrack + 3;
    case 0x1000:
        return controller->mFirstOverlayTrack + 4;
    case 0x2000:
        return controller->mFirstOverlayTrack + 5;
    case 0x4000:
        return controller->mFirstOverlayTrack + 6;
    case 0x8000:
        return controller->mFirstOverlayTrack + 7;
    case 0x10000:
        return controller->mFirstOverlayTrack + 8;
    }
    return -1;
}

static inline EACTrack *TrackFromFlags(EAnimController *controller, eTrackFlags flags)
{
    if (flags & 0x200ff) {
        if (controller->ExecutingFlags() & flags)
            return &controller->mTracks[controller->mMainTrack];
    } else {
        int index = OverlayTrackIndex(controller, flags);
        if (index != -1)
            return &controller->mTracks[index];
    }
    return 0;
}

// The address with the offset first, as three loops here compute it. Name ours.
static inline EACTrack *TrackAt(EAnimController *controller, int index)
{
    return (EACTrack *)(index * sizeof(EACTrack) + (u32)controller->mTracks);
}

static inline void SetPos(EACTrack *track, f32 pos, bool a)
{
    if (track && track->mActive == 1) {
        pos = pos >= 0.0f ? pos <? 1.0f : 0.0f;
        track->mFrame = pos * (track->mAnim->field_0x18 - 1);
        if (a)
            track->mSetFrame = _framecount;
    }
}

static inline f32 Clamp(f32 v, f32 low, f32 high)
{
    return v >= low ? v <? high : low;
}

static inline f32 Clamp01(f32 v)
{
    return v >= 0.0f ? v <? 1.0f : 0.0f;
}

static inline void SetFrame(EACTrack *track, f32 frame, bool a)
{
    if (track && track->mActive == 1) {
        if (track->mAnim)
            track->mFrame = Clamp(frame, 0.0f, track->mAnim->field_0x18 - 1);
        else
            track->mFrame = frame;
        if (a)
            track->mSetFrame = _framecount;
    }
}

static inline void SetSpeed(EACTrack *track, f32 speed)
{
    if (track && track->mActive == 1) {
        if (speed < 0.0f)
            track->mFlags |= 0x8000000;
        else
            track->mFlags &= ~0x8000000;
        track->mSpeed = speed;
    }
}

static inline void SetBlendSmooth(EAnimController *controller, EACTrack *track, f32 to, f32 time,
    f32 a)
{
    if (track && track->mActive == 1 && to != track->mBlendTo) {
        track->mBlendMode = 2;
        track->field_0x68 = a;
        track->mBlendTo = to;
        track->field_0x64 = time;
        track->field_0x78 = time;
        if (to != 0.0f)
            controller->SetTrackActive(track, true);
    }
}

// The position as a part of the clip, 0 to 1. Name ours.
static inline f32 Pos(EACTrack *track)
{
    if (track && track->mActive == 1)
        return track->mFrame / (track->mAnim->field_0x18 - 1);
    return 0.0f;
}

// GetSlavePos's body. Name ours.
static inline f32 SlavePos(EACTrack *slave, EACTrack *master)
{
    f32 length = slave->mAnim->field_0x18 - 1;
    f32 pos = master->mFrame / (master->mAnim->field_0x18 - 1) + slave->mPhaseLockOffset;
    while (pos > 1.0f)
        pos -= 1.0f;
    pos *= length;
    return pos;
}

EACTrack::EACTrack()
{
    mFrameFunc = 0;
    mNodeFunc = 0;
    mCleanup = 0;
    field_0x4c = 0.0f;
    mFrame = 0.0f;
    mSpeed = 1.0f;
    field_0x0 = 1.0f;
    mBlendMode = 0;
    mBlendAge = 0.0f;
    mStreams = 0;
    mMorphStreams.Deallocate();
    mPhaseLock = -1;
    mPhaseLockOffset = 0.0f;
    mIntensity = 1.0f;
    mBlendFactors = 0;
    mActive = 0;
    field_0xc8 = 0;
    mFlags = 0;
    field_0x40 = 0;
    field_0x3c = 0;
    mScale = 1.0f;
}

EAnimController::EAnimController()
{
    mFlags = 2;
    mMainTrack = -1;
    field_0x74 = 0;
    mFirstOverlayTrack = 0;
    mOverlayTrackCount = 0;
    mTrackCount = 0;
    mTracks = 0;
    field_0x78 = 0;
    mStates.mNodes = 0;
    mStates.field_0x4 = false;
    mStates.mMorphWeights = 0;
    mNodeMatrices = 0;
    field_0x1c = 0;
    field_0x20 = 0;
    field_0x24[0] = 0;
    field_0x24[1] = 0;
    mNodeInfo = 0;
    ClearLastComputeFrame();
    field_0x34 = -1;
    field_0x30 = -1;
    field_0x5c = 1.0f;
    field_0x64 = false;
    field_0x20 = 0;
    mPostCompute = 0;
    mPostComputeContext = 0;
    mModelScale = 1.0f;
    field_0x24[1] = 0;
    field_0x24[0] = 0;
    mAnimValid = 1;
    field_0x7c = false;
    field_0x8c = 0;
    field_0xa8 = -1;
    field_0xac = -1;
}

void EAnimController::Deallocate()
{
    StopAllTracks();
    DeallocateNodes();
    if (mStates.mNodes) {
        MainHeap()->Free(mStates.mNodes);
        mStates.mNodes = 0;
    }
    if (mStates.mMorphWeights) {
        MainHeap()->Free(mStates.mMorphWeights);
        mStates.mMorphWeights = 0;
    }
    if (mTracks) {
        delete[] mTracks;
        mTracks = 0;
    }
    if (field_0x78) {
        MainHeap()->Free(field_0x78);
        field_0x78 = 0;
    }
    mMainTrack = -1;
    field_0x74 = 0;
    mFirstOverlayTrack = 0;
    mOverlayTrackCount = 0;
    mTrackCount = 0;
    mNodeInfo = 0;
}

void EAnimController::Init(u32 skeleton, eAnimatedObjectType type, u32 flags)
{
    Deallocate();
    mNodeInfo = (NodeInfo *)_characterman.AddRef(skeleton, 0, 0);
    mFlags = flags | (mFlags & 2);
    if (GetNodeCount() > 0) {
        u32 size = GetNodeCount() * sizeof(EMat4);
        int i;
        for (i = 0; i < 2; i++) {
            field_0x24[i] = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
            if (field_0x24[i]) {
                for (int j = 0; j < GetNodeCount(); j++)
                    ((EMat4 *)field_0x24[i])[j].Id();
            }
        }
        mNodeMatrices = (EMat4 *)field_0x24[0];
        u32 stateSize = GetNodeCount() * sizeof(EACNodeState);
        mStates.mNodes = (EACNodeState *)MainHeap()->MallocAlignedWrapper(stateSize, 16, 0, 0);
        if (mStates.mNodes) {
            int count = GetNodeCount();
            for (i = 0; i < count; i++)
                mStates.mNodes[i].Init();
        }
    }
    mStates.field_0x4 = false;
    mStates.mMorphWeights = (f32 *)MainHeap()->MallocAlignedWrapper(24 * sizeof(f32), 16, 0, 0);
    if (mStates.mMorphWeights)
        memset(mStates.mMorphWeights, 0, 24 * sizeof(f32));
    switch ((int)type) {
    case 1:
        mFirstOverlayTrack = 3;
        mOverlayTrackCount = 0;
        break;
    case 2:
        mFirstOverlayTrack = 3;
        mOverlayTrackCount = 0;
        break;
    case 3:
        mFirstOverlayTrack = 3;
        mOverlayTrackCount = 0;
        break;
    case 4:
        mFirstOverlayTrack = 3;
        mOverlayTrackCount = 0;
        break;
    case 5:
        mFirstOverlayTrack = 1;
        mOverlayTrackCount = 0;
        break;
    case 6:
        mFirstOverlayTrack = 3;
        mOverlayTrackCount = 1;
        break;
    case 0:
    default:
        mFirstOverlayTrack = 6;
        mOverlayTrackCount = 9;
        break;
    }
    mTrackCount = mFirstOverlayTrack + mOverlayTrackCount;
    if (mTrackCount > 0)
        mTracks = new EACTrack[mTrackCount];
    if (mFirstOverlayTrack - 1 > 0)
        field_0x78 = (s8 *)MainHeap()->MallocWrapper(mFirstOverlayTrack - 1, 0);
    else
        field_0x78 = 0;
    if (mTracks) {
        if (field_0x78)
            memset(field_0x78, -1, mFirstOverlayTrack - 1);
        for (int i = 0; i < mTrackCount; i++) {
            mTracks[i].mIndex = i;
            if (i > mFirstOverlayTrack - 1)
                mTracks[i].mFlags = GetNonMainTrackFlagFromIndex(i);
        }
    } else {
        if (field_0x78) {
            MainHeap()->Free(field_0x78);
            field_0x78 = 0;
        }
        mFirstOverlayTrack = 0;
        mOverlayTrackCount = 0;
        mTrackCount = 0;
    }
    UpdateEnableBoneTranslationFlag();
}

// 88 of 90 words line up: the game loads mTracks into v0 for the last test, ours into a0. Tried:
// the two returns either way round, a local result, a local track pointer, TrackAt.
#ifdef NON_MATCHING
bool EAnimController::IsTrackValid(eTrackFlags track)
{
    int index = -1;
    if (track & 0x200ff) {
        if (ExecutingFlags() & track)
            index = mMainTrack;
    } else {
        index = OverlayTrackIndex(this, track);
    }
    return index != -1 ? mTracks[index].mActive == 1 : false;
}
#endif

void EAnimController::SuspendTrack(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        found->mFlags |= 0x10000000;
}

void EAnimController::SuspendTrack(EACTrack *track)
{
    if (track && track->mActive == 1)
        track->mFlags |= 0x10000000;
}

void EAnimController::ResumeTrack(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        found->mFlags &= ~0x10000000;
}

void EAnimController::Update(EVec3 *position, EVec3 *rotation, EVec3 scale)
{
    field_0x30 = _framecount;
    if (((int)mFlags >> 1) & 1) {
        EVec3 trans(0.0f);
        EVec3 turn(0.0f);
        TNodeList<EACEventRange *> ranges(true);
        bool locked = false;
        int i;
        pad_0x4 = 0;
        for (i = 0; i < mTrackCount; i++) {
            EACTrack *track = TrackAt(this, i);
            if (track->mActive == 1) {
                if (track->mPhaseLock == -1)
                    UpdateTrack(track, trans, turn, ranges);
                else
                    locked = true;
            }
        }
        // The locked ones follow the others, so they go second.
        if (locked == true) {
            for (i = 0; i < mTrackCount; i++) {
                EACTrack *track = TrackAt(this, i);
                if (track->mActive == 1 && track->mPhaseLock != -1)
                    UpdateTrack(track, trans, turn, ranges);
            }
        }
        if (position) {
            trans = trans * scale;
            if (rotation) {
                // Halfway between the old heading and the new.
                EVec3 angles(rotation->x + turn.x * 0.5f, rotation->y + turn.y * 0.5f,
                    rotation->z + turn.z * 0.5f);
                if (angles.x != 0.0f) {
                    EMat4 mat;
                    mat.RotateX(angles.x);
                    trans = trans * mat;
                }
                if (angles.y != 0.0f) {
                    EMat4 mat;
                    mat.RotateY(angles.y);
                    trans = trans * mat;
                }
                if (angles.z != 0.0f) {
                    EMat4 mat;
                    mat.RotateZ(angles.z);
                    trans = trans * mat;
                }
            }
            *position += trans;
        }
        if (rotation)
            *rotation += turn;
    }
}

void EAnimController::ProcessEvents(TNodeList<EACEventRange *> &ranges, bool collect)
{
    mEvents.RemoveAll();
    for (NLIteratorPtrType *node = ranges.Head(); node; node = node->mNext) {
        EACEventRange *range = ranges.GetValue(node);
        if (collect) {
            f32 low, high;
            if (range->mFrom <= range->mTo) {
                low = range->mFrom;
                high = range->mTo;
            } else {
                low = range->mTo;
                high = range->mFrom;
            }
            TArray<EAnimEvent, TArrayERAnimAllocator> &events = range->mTrack->mAnim->mEvents;
            int count = events.GetCount();
            for (int i = 0; i < count; i++) {
                f32 frame = events[i].mFrame;
                if (frame >= low && frame <= high && frame != range->mTrack->field_0x58)
                    mEvents.AddTail((u32)&events[i]);
            }
        }
        range->mTrack->field_0x58 = range->mTo;
    }
    ranges.DeleteAll();
}

void EAnimController::Compute(const EMat4 &mat, u32 frame)
{
    int first;
    int &active = first;
    EACTrack *outgoing = 0;
    bool needed = IsComputeNeeded(active, frame);
    if (needed && first < mTrackCount) {
        EACAttributeStates &pose = mStates;
        memset(mStates.mMorphWeights, 0, 24 * sizeof(f32));
        EACAttributeStates states;
        int index;
        EACTrack *track = GetFirstTrack(index);
        AvoidInitialization(index, track);
        field_0x64 = false;
        if (!(track->mFlags & 0x10000000)) {
            if (track->mActive == 1 && track->mAnim && track->mIntensity > 0.0f) {
                Animate(track, pose);
                if (track->mFlags & 0x2000000)
                    MirrorBones(mStates.mNodes);
            } else if (track->mNodeFunc) {
                track->mNodeFunc(track->mContext, track, *(EMat4 *)0, Character(this),
                    mStates.mNodes);
            }
        }
        FindAndBlendStaticallyBlendedTracks(track);
        ComputeBlendOutgoingTracks(states, outgoing);
        if (outgoing)
            BlendTrackAttributes(outgoing, states, pose);
        if (IsMirrorNeeded())
            MirrorBones(mStates.mNodes);
        BlendAllOverlayTracks(states, mat);
        ComputeMatrices(mat);
        if (mPostCompute)
            mPostCompute(mPostComputeContext, mat, Character(this), mNodeMatrices);
    }
}

void EAnimController::AllocateNodeMatrices()
{
    if ((u32)field_0x34 == _framecount)
        return;
    field_0x34 = _framecount;
    if (field_0x24[_evenodd])
        mNodeMatrices = (EMat4 *)field_0x24[_evenodd];
    else if (GetNodeCount())
        mNodeMatrices = (EMat4 *)_frag.Alloc(GetNodeCount() * sizeof(EMat4), 16);
    else
        mNodeMatrices = 0;
}

void EAnimController::CalcTightBoundBox(const EMat4 &mat, EBound3 &box, bool *nodes)
{
    Compute(mat, _framecount);
    bool first = true;
    box.mMin = box.mMax = EVec3(0.0f);
    for (int i = 0; i < GetNodeCount(); i++) {
        if (!nodes || nodes[i]) {
            EVec3 pos = CalcNodePos(i);
            if (first) {
                first = false;
                box.mMin = box.mMax = pos;
            } else {
                box += pos;
            }
        }
    }
}

// The stack slots show that these two store their answer themselves. Names ours.
static inline void Lerp(EVec3 &result, const EVec3 &a, const EVec3 &b, f32 amount)
{
    result = a + (b - a) * amount;
}

// Name ours: a stretch of a clip whose events are due.
static inline void AddRange(ENodeList &ranges, EACTrack *track, f32 from, f32 to)
{
    EACEventRange *range = new EACEventRange;
    if (range) {
        range->mTrack = track;
        range->mFrom = from;
        range->mTo = to;
        ranges.AddTail((u32)range);
    }
}

// Moves a track on, blends its root's motion into `trans` and lists the stretches it played.
void EAnimController::UpdateTrack(EACTrack *track, EVec3 &trans, EVec3 &rotation,
    TNodeList<EACEventRange *> &ranges)
{
    if (!track->mActive)
        return;
    track->mFlags &= ~0x40000;
    if (track->mAnim) {
        ENodeList played;
        if (track->mBlendMode) {
            BlendTrackIntensity(track);
            if (!track->mActive)
                return;
        }
        f32 weight = track->mIntensity;
        if (track->mFlags & 0x20000)
            weight = 1.0f;
        bool collect = false;
        if (weight > 0.0f)
            collect = track->mAnim->mEvents.mCount != 0;
        EVec3 moved(0.0f);
        int hasRoot = track->field_0x8 & 7;
        f32 wanted = 0.0f;
        if (track->mLastFrame == -1.0f)
            track->mLastFrame = track->mFrame;
        if (track->mPhaseLock == -1 && track->mSetFrame == _framecount) {
            wanted = track->mFrame;
            track->mFrame = track->mLastFrame;
        }
        EVec3 root;
        if (hasRoot)
            root = GetAnimRootNodeTrans(track);
        else
            root = EVec3(0.0f);
        f32 end = track->mAnim->field_0x18 - 1;
        f32 start = track->mFrame;
        bool finished = false;
        if (track->mPhaseLock == -1 && track->mSetFrame != _framecount) {
            f32 frame = start + _dt * field_0x5c * track->mSpeed * track->field_0x0;
            track->mFrame = frame;
            if (frame > end) {
                track->mComplete = true;
                switch (track->field_0x11) {
                case 0: {
                    if (collect)
                        AddRange(played, track, start, end);
                    if (hasRoot) {
                        f32 kept = track->mFrame;
                        track->mFrame = end;
                        EVec3 now = GetAnimRootNodeTrans(track);
                        moved += now - root;
                        track->mFrame = 0.0f;
                        root = GetAnimRootNodeTrans(track);
                        track->mFrame = kept;
                    }
                    while (track->mFrame > end)
                        track->mFrame -= end;
                    if (track->mFrame < 0.0f)
                        track->mFrame = 0.0f;
                    if (collect)
                        AddRange(played, track, 0.0f, track->mFrame);
                    break;
                }
                case 1:
                    track->mFrame = end;
                    if (collect)
                        AddRange(played, track, start, end);
                    break;
                case 2:
                    track->mFrame = end;
                    finished = true;
                    break;
                }
            } else if (frame < 0.0f) {
                track->mComplete = true;
                switch (track->field_0x11) {
                case 0: {
                    if (collect)
                        AddRange(played, track, start, 0.0f);
                    if (hasRoot) {
                        f32 kept = track->mFrame;
                        track->mFrame = 0.0f;
                        EVec3 now = GetAnimRootNodeTrans(track);
                        moved += now - root;
                        track->mFrame = end;
                        root = GetAnimRootNodeTrans(track);
                        track->mFrame = kept;
                    }
                    while (track->mFrame < 0.0f)
                        track->mFrame += end;
                    if (track->mFrame >= end)
                        track->mFrame = end;
                    if (collect)
                        AddRange(played, track, end, track->mFrame);
                    break;
                }
                case 1:
                    track->mFrame = 0.0f;
                    if (collect)
                        AddRange(played, track, start, 0.0f);
                    break;
                case 2:
                    track->mFrame = 0.0f;
                    break;
                }
            } else if (collect) {
                AddRange(played, track, start, frame);
            }
        } else {
            if (track->mPhaseLock != -1)
                wanted = GetSlavePos(track, &mTracks[track->mPhaseLock]);
            if (wanted != start) {
                f32 forward, backward;
                if (wanted > start) {
                    backward = end - wanted + start;
                    forward = wanted - start;
                } else {
                    backward = start - wanted;
                    forward = end - start + wanted;
                }
                // The shorter way round.
                if (forward < backward) {
                    if (wanted < track->mFrame) {
                        track->mFrame = end;
                        if (collect) {
                            AddRange(played, track, start, end);
                            AddRange(played, track, 0.0f, wanted);
                        }
                        if (hasRoot) {
                            EVec3 now = GetAnimRootNodeTrans(track);
                            moved += now - root;
                            track->mFrame = 0.0f;
                            root = GetAnimRootNodeTrans(track);
                        }
                    } else if (collect) {
                        AddRange(played, track, start, wanted);
                    }
                } else {
                    if (wanted > track->mFrame) {
                        track->mFrame = 0.0f;
                        if (collect) {
                            AddRange(played, track, start, 0.0f);
                            AddRange(played, track, end, wanted);
                        }
                        if (hasRoot) {
                            EVec3 now = GetAnimRootNodeTrans(track);
                            moved += now - root;
                            track->mFrame = end;
                            root = GetAnimRootNodeTrans(track);
                        }
                    } else if (collect) {
                        AddRange(played, track, start, wanted);
                    }
                }
                track->mFrame = wanted;
            }
        }
        if (finished) {
            DeactivateTrack(track);
        } else {
            track->mLastFrame = track->mFrame;
            if (track->mBlendFactors)
                weight *= track->mBlendFactors[0];
            if (hasRoot) {
                EVec3 now = GetAnimRootNodeTrans(track);
                moved += now - root;
                for (int i = 0; i < 3; i++) {
                    int bit = 1 << i;
                    if (track->field_0x8 & bit) {
                        if (track->field_0x8 & 0x100)
                            (&trans.x)[i] += weight * (&moved.x)[i];
                        else
                            (&trans.x)[i] += weight * ((&moved.x)[i] - (&trans.x)[i]);
                    } else if (!(track->field_0x8 & 0x100)) {
                        (&trans.x)[i] += weight * -(&trans.x)[i];
                    }
                }
            } else if (!(track->field_0x8 & 0x100)) {
                Lerp(trans, trans, gZeroVec3, weight);
            }
            if (collect) {
                if (!(track->field_0x8 & 0x100) && weight == 1.0f)
                    ProcessEvents(ranges, false);
                ((ENodeList &)ranges).AddTail(played);
            }
        }
    } else if (track->mFrameFunc) {
        track->mFrameFunc(track->mContext, track, (ERCharacter *)mNodeInfo.Ptr(), trans, rotation);
    }
}

// The four attributes only some clips have: the node's visibility, field_0x28, 0x30, 0x34 and 0x38.
void EAnimController::AnimateSpecial(ERAnim *anim, f32 frame, EACTrackNodeStreams *streams,
    EACNodeState *last, EAnimNodeDataPos *data, EACNodeState &state)
{
    if (data->mVisible && !(last->mFlags & 0x10)) {
        bool visible;
        if (data->mVisible > 0)
            visible = anim->field_0x50[data->mVisible] != 0.0f;
        else if (streams->mVisible)
            visible = streams->mVisible->GetFrame(frame);
        else
            visible = true;
        if (visible)
            state.mFlags &= ~8;
        else
            state.mFlags |= 8;
    }
    int at14 = data->field_0x14;
    if (at14) {
        state.mFlags |= 0x20;
        if (at14 > 0) {
            state.field_0x28.Set(anim->field_0x50[at14],
                anim->field_0x50[at14 + 1],
                anim->field_0x50[at14 + 2]);
        } else if (streams->field_0x14) {
            state.field_0x28.Set(streams->field_0x14->GetFrame(frame));
        } else {
            state.field_0x28.Set(EVec3(1.0f, 1.0f, 1.0f));
            state.mFlags &= ~0x20;
        }
    } else {
        state.field_0x28.Set(EVec3(1.0f, 1.0f, 1.0f));
    }
    int at18 = data->field_0x18;
    if (at18) {
        state.mFlags |= 0x40;
        if (at18 > 0) {
            state.field_0x30 = anim->field_0x50[at18];
        } else if (streams->field_0x18) {
            state.field_0x30 = streams->field_0x18->GetFrame(frame);
        } else {
            state.field_0x30 = 1.0f;
            state.mFlags &= ~0x40;
        }
    } else {
        state.field_0x30 = 1.0f;
    }
    int at1C = data->field_0x1c;
    if (at1C) {
        state.mFlags |= 0x80;
        if (at1C > 0) {
            state.field_0x34 = anim->field_0x50[at1C];
        } else if (streams->field_0x1c) {
            state.field_0x34 = streams->field_0x1c->GetFrame(frame);
        } else {
            state.field_0x34 = 10.0f;
            state.mFlags &= ~0x80;
        }
    } else {
        state.field_0x34 = 10.0f;
    }
    int at20 = data->field_0x20;
    if (at20) {
        state.mFlags |= 0x100;
        if (at20 > 0) {
            state.field_0x38 = anim->field_0x50[at20];
        } else if (streams->field_0x20) {
            state.field_0x38 = streams->field_0x20->GetFrame(frame);
        } else {
            state.field_0x38 = 0.0f;
            state.mFlags &= ~0x100;
        }
    } else {
        state.field_0x38 = 0.0f;
    }
}

// Name ours. The void pointers keep the compiler from expanding the copy in place.
static inline void CopyMorphWeights(void *to, const void *from)
{
    memcpy(to, from, 24 * sizeof(f32));
}

// Name ours.
static inline const EVec2 &Flat(const EVec3 &v)
{
    return *(const EVec2 *)&v;
}

void EAnimController::BlendTrackAttributes(EACTrack *track, const EACAttributeStates &from,
    EACAttributeStates &to)
{
    f32 intensity = track->mIntensity;
    int layered = track->field_0x8 & 0x100;
    EACNodeState *source = from.mNodes;
    EACNodeState *target = to.mNodes;
    int count = GetNodeCount();
    for (int i = 0; i < count; source++, target++, i++) {
        f32 weight = intensity;
        if (track->mBlendFactors)
            weight *= track->mBlendFactors[i];
        if (weight == 0.0f)
            continue;
        if (layered) {
            Layer(weight, *target, *source);
        } else if (weight == 1.0f) {
            *target = *source;
        } else {
            EVec3 axis(0.0f, 0.0f, 1.0f);
            EVec3 before(target->mPosition);
            f32 targetTurn = target->mRotation.ExtractAxisRotation(axis);
            f32 sourceTurn = source->mRotation.ExtractAxisRotation(axis);
            Blend(weight, *target, *source);
            if (field_0xac != field_0xa8 || Character(this)->field_0x8 == 0x12003CA9
                || Character(this)->field_0x8 == 0x887DF042) {
                if ((track->mFlags & 0xc) && i == field_0xac) {
                    axis.x = 1.0f;
                    axis.z = 0.0f;
                    f32 x = target->mRotation.ExtractAxisRotation(axis);
                    targetTurn = intensity * sourceTurn;
                    axis.x = 0.0f;
                    axis.y = 1.0f;
                    f32 y = target->mRotation.ExtractAxisRotation(axis);
                    target->mRotation.Set(x, y, targetTurn);
                }
            } else {
                if (i <= field_0xa8) {
                    // A root far from where the clip has it stays where it was.
                    EVec2 apart = EVec2(Flat(before)) - EVec2(Flat(source->mPosition));
                    if (apart.x * apart.x + apart.y * apart.y > 0.35f * 0.35f) {
                        target->mPosition.x = before.x;
                        target->mPosition.y = before.y;
                    }
                    f32 height = before.z - source->mPosition.z;
                    if ((height >= 0.0f ? height : -height) > 0.35f)
                        target->mPosition.z = before.z;
                }
                if (i <= field_0xac) {
                    sourceTurn = __builtin_fabsf(targetTurn - sourceTurn);
                    while (sourceTurn > 3.14159265f)
                        sourceTurn -= 6.2831853f;
                    if (sourceTurn > kBlendZRotationCutoff) {
                        axis.x = 1.0f;
                        axis.z = 0.0f;
                        f32 x = target->mRotation.ExtractAxisRotation(axis);
                        axis.x = 0.0f;
                        axis.y = 1.0f;
                        f32 y = target->mRotation.ExtractAxisRotation(axis);
                        target->mRotation.Set(x, y, targetTurn);
                    }
                }
            }
        }
    }
    if (from.field_0x4) {
        if (!to.field_0x4) {
            to.field_0x4 = true;
            CopyMorphWeights(to.mMorphWeights, from.mMorphWeights);
        } else {
            for (int i = 0; i < 24; i++) {
                if (intensity != 0.0f) {
                    if (layered)
                        to.mMorphWeights[i] += intensity * from.mMorphWeights[i];
                    else if (intensity == 1.0f)
                        CopyMorphWeights(to.mMorphWeights, from.mMorphWeights);
                    else
                        to.mMorphWeights[i] += intensity * (from.mMorphWeights[i] - to.mMorphWeights[i]);
                }
            }
        }
    }
}

// The pose of a track's current frame.
void EAnimController::Animate(EACTrack *track, EACAttributeStates &states)
{
    ERAnim *anim = track->mAnim;
    f32 frame = track->mFrame;
    EAnimNodeDataPos *data = anim->mNodes.mData;
    EACTrackNodeStreams *streams = track->mStreams;
    EACNodeState *node = states.mNodes;
    int count = GetNodeCount();
    if (streams) {
        for (int i = 0; i < count; data++, streams++, node++, i++) {
            EACNodeState state;
            if (node->mFlags & 0x10)
                state.mFlags = node->mFlags & 0x18;
            else
                state.mFlags = 0;
            f32 weight = track->mIntensity;
            if (track->mBlendFactors)
                weight *= track->mBlendFactors[i];
            if (weight == 0.0f)
                continue;
            if (data->mRotation) {
                if (data->mRotation > 0) {
                    state.mRotation = *(EQuat *)&anim->field_0x50[data->mRotation];
                    state.mFlags |= 1;
                } else if (streams->mRotation) {
                    state.mRotation = streams->mRotation->GetFrame(frame);
                    state.mFlags |= 1;
                } else if (streams->mRotation1Dof) {
                    state.mRotation = streams->mRotation1Dof->GetFrame(frame);
                    state.mFlags |= 1;
                } else {
                    state.mRotation.Id();
                }
            } else {
                state.mRotation.Id();
            }
            if (data->field_0xc == 0) {
                state.mPosition = EVec3(0.0f);
            } else {
                if (data->field_0xc > 0) {
                    state.mPosition = *(EVec3 *)&anim->field_0x50[data->field_0xc];
                    state.mFlags |= 1;
                } else if (streams->field_0x8) {
                    state.mPosition = streams->field_0x8->GetFrame(frame);
                    state.mFlags |= 1;
                } else {
                    state.mPosition = EVec3(0.0f);
                }
                if (track->mScale != 1.0f)
                    state.mPosition *= track->mScale;
                if (i <= field_0xa8) {
                    if (track->mFlags & 2)
                        state.mPosition.y = 0.0f;
                    else if (track->mFlags & 0x40)
                        state.mPosition.x = 0.0f;
                }
            }
            int scale = data->field_0x8;
            if (scale == 0) {
                state.mScale = EVec3(1.0f);
            } else {
                if (scale > 0) {
                    state.mFlags |= 3;
                    state.mScale = *(EVec3 *)&anim->field_0x50[scale];
                } else if (streams->field_0xc) {
                    state.mScale = streams->field_0xc->GetFrame(frame);
                    state.mFlags |= 3;
                } else {
                    state.mScale = EVec3(1.0f);
                }
                if (state.mScale.x != state.mScale.y || state.mScale.x != state.mScale.z) {
                    state.mFlags |= 4;
                    field_0x64 = true;
                }
            }
            if (data->mVisible || data->field_0x1c || data->field_0x18 || data->field_0x14
                || data->field_0x20)
                AnimateSpecial(anim, frame, streams, node, data, state);
            if (i == 0) {
                // The root stays where frame 0 has it on the axes the clip's settings name.
                for (int j = 0; j < 3; j++) {
                    int bit = 1 << j;
                    if (track->field_0x8 & bit)
                        (&state.mPosition.x)[j] = (&track->mRootTrans.x)[j];
                }
            }
            *node = state;
            pad_0x4 |= state.mFlags;
        }
    }
    AnimateMorphChannels(track, states);
}

void EAnimController::Blend(f32 amount, EACNodeState &to, const EACNodeState &from)
{
    to.mFlags |= from.mFlags;
    to.mRotation.Slerp(amount, to.mRotation, from.mRotation);
    Lerp(to.mPosition, to.mPosition, from.mPosition, amount);
    Lerp(to.mScale, to.mScale, from.mScale, amount);
}

// Adds a pose to another one, where Blend moves towards it.
void EAnimController::Layer(f32 amount, EACNodeState &to, const EACNodeState &from)
{
    EQuat rotation;
    to.mFlags |= from.mFlags;
    rotation.Scale(amount, from.mRotation);
    to.mRotation = rotation * to.mRotation;
    to.mPosition += amount * from.mPosition;
    Lerp(to.mScale, to.mScale, to.mScale * from.mScale, amount);
}

// Each node's matrix: the pose about the node's own origin, then the parent's matrix. In this one a
// node can keep its parent's scale out.
// 148 of 270 words line up: the game keeps `count` in fp and the node on the stack, and works out
// the pivot's address at the top of each pass; ours does the opposite. Tried: count lowered first
// or last, the pivot as a reference or not at all, the node by index with and without a local.
#ifdef NON_MATCHING
void EAnimController::ComputeNonUniformScaleMatrices(const EMat4 &mat)
{
    int count = GetNodeCount();
    EMat4 *matrix = mNodeMatrices;
    EMat4 *matrices = matrix;
    const EMat4 *parent = 0;
    EACNodeState *state = mStates.mNodes;
    ECharacterNode *node = Character(this)->mNodes.mData;
    u32 index = 0;
    do {
        const EVec3 &pivot = node->field_0x10;
        if (parent)
            parent = &matrices[node->field_0x0];
        else
            parent = &mat;
        EMat4 local;
        if (state->mFlags & 1) {
            if (state->mFlags & 2) {
                if ((state->mFlags & 4) && !node->field_0xb0) {
                    EMat4 inverse(node->field_0x70);
                    inverse.PreTranslate(-pivot);
                    EMat4 pose;
                    (state->mRotation * node->field_0x1c).ToMat4(pose);
                    pose.PreScale(state->mScale);
                    pose.PostTranslate(state->mPosition + pivot);
                    EMat4 product;
                    product.Mult4x4(inverse, pose);
                    local = product;
                } else {
                    state->mRotation.ToMat4(local);
                    local.PreScale(state->mScale);
                    local.PreTranslate(-pivot);
                    local.PostTranslate(state->mPosition + pivot);
                }
            } else {
                state->mRotation.ToMat4(local);
                local.PreTranslate(-pivot);
                local.PostTranslate(state->mPosition + pivot);
            }
            if (mFlags & 4)
                RunTimeBoneTranslation(local, index, false);
            matrix->Mult4x4(local, *parent);
        } else if ((mFlags & 4) && RunTimeBoneTranslation(local, index, true)) {
            matrix->Mult4x4(local, *parent);
        } else {
            *matrix = *parent;
        }
        state->mPosition = *(EVec3 *)matrix->m[3];
        count--;
        matrix++;
        node++;
        index++;
        state++;
    } while (count);
}
#endif

// RunTimeBoneTranslation's body. Name ours.
static inline bool TranslateBone(EAnimController *controller, EMat4 &mat, u32 node, bool reset)
{
    bool found = false;
    ERedBlackTreeNode *entry = controller->field_0x90.Find(node, 0);
    if (entry) {
        if (reset) {
            mat.Id();
            reset = false;
        }
        mat.PostTranslate(*(EVec3 *)ERedBlackTree::GetValue(entry));
        found = true;
    }
    entry = controller->field_0x9c.Find(node, 0);
    if (entry) {
        if (reset)
            mat.Id();
        mat.PostTranslate(*(EVec3 *)ERedBlackTree::GetValue(entry));
        found = true;
    }
    return found;
}

// 98 of 178 words line up, for the same reason as ComputeNonUniformScaleMatrices.
#ifdef NON_MATCHING
void EAnimController::ComputeUniformScaleMatrices(const EMat4 &mat)
{
    int count = GetNodeCount();
    EMat4 *matrix = mNodeMatrices;
    EMat4 *matrices = matrix;
    const EMat4 *parent = 0;
    EACNodeState *state = mStates.mNodes;
    ECharacterNode *node = Character(this)->mNodes.mData;
    u32 index = 0;
    do {
        const EVec3 &pivot = node->field_0x10;
        if (parent)
            parent = &matrices[node->field_0x0];
        else
            parent = &mat;
        EMat4 local;
        if (state->mFlags & 1) {
            state->mRotation.ToMat4(local);
            if (state->mFlags & 2)
                local.PreScale(state->mScale);
            local.PreTranslate(-pivot);
            local.PostTranslate(state->mPosition + pivot);
            if (mFlags & 4)
                TranslateBone(this, local, index, false);
            matrix->Mult4x4(local, *parent);
        } else if ((mFlags & 4) && TranslateBone(this, local, index, true)) {
            matrix->Mult4x4(local, *parent);
        } else {
            *matrix = *parent;
        }
        state->mPosition = *(EVec3 *)matrix->m[3];
        count--;
        matrix++;
        node++;
        index++;
        state++;
    } while (count);
}
#endif

void EAnimController::ComputeMatrices(const EMat4 &mat)
{
    if (GetNodeCount() == 0)
        return;
    AllocateNodeMatrices();
    if (field_0x64)
        ComputeNonUniformScaleMatrices(mat);
    else
        ComputeUniformScaleMatrices(mat);
    if (mModelScale != 1.0f) {
        int count = GetNodeCount();
        EMat4 *matrix = mNodeMatrices;
        EACNodeState *state = mStates.mNodes;
        do {
            matrix->PreScale(mModelScale);
            state->mPosition = *(EVec3 *)matrix->m[3];
            matrix++;
            state++;
        } while (--count);
    }
}

void EAnimController::DeactivateTrack(EACTrack *track)
{
    if (track) {
        if (track->mCleanup)
            track->mCleanup(track->field_0x3c, track->field_0x40);
        EACTrack *blended = 0;
        for (ERedBlackTreeNode *node = track->mLockedTracks.Head(); node;
             node = ERedBlackTree::Next(node)) {
            EACTrack *locked = (EACTrack *)ERedBlackTree::GetValue(node);
            locked->mPhaseLock = -1;
            if (locked->mFlags & 0x4000000)
                blended = locked;
        }
        track->mLockedTracks.RemoveAll();
        if (blended)
            DeactivateTrack(blended);
        if (track->mPhaseLock != -1)
            SetTrackPhaseLock(track, 0, 0.0f);
        if (track->mFlags & 0x80000)
            RemoveOutgoing(track);
        if (track->mActive) {
            DestroyStreams(track);
            track->field_0xc8 = 0;
            track->mAnim = 0;
            track->mActive = 0;
            if (track->mFlags & 0x20000)
                mMainTrack = -1;
        }
        track->mFlags = 0;
    }
}

void EAnimController::CreateStreams(EACTrack *track)
{
    if (!track || !track->mAnim)
        return;
    int count = GetNodeCount();
    u32 size = count * sizeof(EACTrackNodeStreams);
    if (size)
        track->mStreams = (EACTrackNodeStreams *)MainHeap()->MallocWrapper(size, 0);
    else
        track->mStreams = 0;
    if (!track->mStreams)
        return;
    for (int i = 0; i < count; i++) {
        EACTrackNodeStreams &streams = track->mStreams[i];
        EAnimNodeDataPos &pos = track->mAnim->mNodes.mData[i];
        if (pos.mRotation < 0) {
            int bit = -pos.mRotation;
            bool oneAxis = track->mAnim->mBits.GetBits(bit, 1) == 1;
            bit++;
            if (oneAxis) {
                streams.mRotation = 0;
                streams.mRotation1Dof = new ERotDecomp1Dof;
                if (!streams.mRotation1Dof)
                    return;
                streams.mRotation1Dof->Init(&track->mAnim->mBits, bit);
            } else {
                streams.mRotation1Dof = 0;
                streams.mRotation = new ERotDecomp;
                if (!streams.mRotation)
                    return;
                streams.mRotation->Init(&track->mAnim->mBits, bit);
            }
        } else {
            streams.mRotation = 0;
            streams.mRotation1Dof = 0;
        }
#define CREATE_STREAM(T, stream, place)                                                           \
        if (pos.place < 0) {                                                                      \
            streams.stream = new T;                                                               \
            if (!streams.stream)                                                                  \
                return;                                                                           \
            streams.stream->Init(&track->mAnim->mBits, -pos.place);                               \
        } else {                                                                                  \
            streams.stream = 0;                                                                   \
        }
        CREATE_STREAM(EVec3Decomp, field_0x8, field_0xc)
        CREATE_STREAM(EVec3Decomp, field_0xc, field_0x8)
        CREATE_STREAM(EVisInfoDecomp, mVisible, mVisible)
        CREATE_STREAM(EVec3Decomp, field_0x14, field_0x14)
        CREATE_STREAM(ScalarDecomp, field_0x18, field_0x18)
        CREATE_STREAM(ScalarDecomp, field_0x1c, field_0x1c)
        CREATE_STREAM(ScalarDecomp, field_0x20, field_0x20)
#undef CREATE_STREAM
    }
    f32 frame = track->mFrame;
    track->mFrame = 0.0f;
    track->mRootTrans = GetAnimRootNodeTrans(track);
    track->mFrame = frame;
    int channels = track->mAnim->mMorphChannels.mCount;
    track->mMorphStreams.SetSize(channels, 0);
    for (int i = 0; i < channels; i++) {
        EACTrackMorphWeightChannelStreams &streams = track->mMorphStreams[i];
        int place = track->mAnim->mMorphChannels[i].mWeight;
        if (place < 0) {
            streams.mWeight = new ScalarDecomp;
            if (!streams.mWeight)
                return;
            streams.mWeight->Init(&track->mAnim->mBits, -place);
        } else {
            streams.mWeight = 0;
        }
    }
}

void EAnimController::DestroyStreams(EACTrack *track)
{
    if (track) {
        if (track->mStreams) {
            int count = GetNodeCount();
            for (int i = 0; i < count; i++) {
                EACTrackNodeStreams &streams = track->mStreams[i];
                delete streams.mRotation;
                streams.mRotation = 0;
                delete streams.mRotation1Dof;
                streams.mRotation1Dof = 0;
                delete streams.field_0xc;
                streams.field_0xc = 0;
                delete streams.field_0x8;
                streams.field_0x8 = 0;
                delete streams.mVisible;
                streams.mVisible = 0;
                delete streams.field_0x14;
                streams.field_0x14 = 0;
                delete streams.field_0x18;
                streams.field_0x18 = 0;
                delete streams.field_0x1c;
                streams.field_0x1c = 0;
                delete streams.field_0x20;
                streams.field_0x20 = 0;
            }
            int channels = track->mMorphStreams.GetCount();
            for (int i = 0; i < channels; i++) {
                EACTrackMorphWeightChannelStreams &streams = track->mMorphStreams.mData[i];
                delete streams.mWeight;
                streams.mWeight = 0;
            }
            MainHeap()->Free(track->mStreams);
            track->mStreams = 0;
        }
        track->mMorphStreams.Deallocate();
    }
}

// A main track that nothing uses, or the quietest one, stopped. Name ours.
static inline EACTrack *FreeMainTrack(EAnimController *controller)
{
    int quietest = -1;
    f32 least = 2.0f;
    int i;
    for (i = 0; i <= controller->mFirstOverlayTrack - 1; i++) {
        if (i == controller->mMainTrack)
            continue;
        u32 slot;
        for (slot = 0; slot < (u32)controller->field_0x74; slot++) {
            if (controller->field_0x78[slot] == i) {
                if (controller->mTracks[i].mIntensity < least) {
                    least = controller->mTracks[i].mIntensity;
                    quietest = i;
                }
                break;
            }
        }
        if (slot >= (u32)controller->field_0x74) {
            if (!controller->mTracks[i].mActive || !controller->mTracks[i].mAnim) {
                controller->mTracks[i].mActive = 0;
                controller->mTracks[i].mFlags = 0;
                break;
            }
            if (controller->mTracks[i].mIntensity < least) {
                least = controller->mTracks[i].mIntensity;
                quietest = i;
            }
        }
    }
    if (i > controller->mFirstOverlayTrack - 1) {
        controller->DeactivateTrack(&controller->mTracks[quietest]);
        return &controller->mTracks[quietest];
    }
    return &controller->mTracks[i];
}

// Name ours.
static inline EACTrack *OutgoingTrack(EAnimController *controller, int slot)
{
    int index = controller->field_0x78[slot];
    return index != -1 ? &controller->mTracks[index] : 0;
}

// Starts a clip. `mode` says how the main track's last clip ends: 0 at once, 1 to 3 blended out,
// 5 locked to the new one, -1 as the clip itself asks. `old` receives the track that is ending.
EACTrack *EAnimController::SetTrackAnim(eTrackFlags track, u32 id, int mode, f32 blendTime,
    EACTrack **old)
{
    EACTrack *outgoing = 0;
    EACTrack *found;
    bool main = false;
    if (!mTracks)
        return 0;
    if (track & 0x200ff) {
        found = GetMainTrack();
        main = true;
    } else {
        found = TrackFromFlags(this, track);
    }
    if (found && found->mActive == 1 && found->mAnim && found->mAnim->field_0x8 == id
        && !found->mComplete) {
        if (old)
            *old = 0;
        return found;
    }
    ERAnim *anim = (ERAnim *)_animman.AddRef(id, 0, 0);
    if (!anim)
        return 0;
    if (main == true) {
        if (found) {
            if (found->mFlags & 0x40000) {
                outgoing = OutgoingTrack(this, 0);
                SetTrackActive(found, false);
            } else {
                if (mode != 5) {
                    found->mFlags &= ~0x20000;
                    f32 time;
                    if (blendTime == -1.0f)
                        time = kEACDefaultBlendTime;
                    else
                        time = blendTime;
                    switch (mode) {
                    case 1:
                        SetTrackBlendHermite(found, 0.0f, time, 0.0f, 0.0f);
                        break;
                    case 2:
                        SetTrackBlendSmooth(found, 0.0f, time, 0.01f);
                        break;
                    case 0:
                        SetTrackIntensity(found, 0.0f, true);
                        break;
                    case 3:
                        SetTrackBlend(found, 0.0f);
                        break;
                    case 4:
                        break;
                    case -1:
                    default:
                        if (found->mAnim->field_0x8 != id) {
                            if (found->field_0x8 & 0x400)
                                SetTrackBlend(found, 0.0f);
                            else
                                SetTrackBlendSmooth(found, 0.0f, time, 0.01f);
                        } else {
                            SetTrackIntensity(found, 0.0f, true);
                        }
                        break;
                    }
                    if (found->mActive)
                        found->mFlags |= 0x80000;
                    outgoing = found;
                    if (found->mActive == 1) {
                        for (u32 i = 0; i < (u32)field_0x74; i++) {
                            EACTrack *other = &mTracks[field_0x78[i]];
                            if (other->mAnim) {
                                if (other->mAnim->field_0x8 == found->mAnim->field_0x8) {
                                    DeactivateTrack(other);
                                    break;
                                }
                            } else {
                                field_0x78[i] = -1;
                                field_0x74 = i;
                                break;
                            }
                        }
                        // The outgoing tracks move up one place.
                        for (int i = field_0x74 - 1; i >= 0; i--) {
                            EACTrack *other = &mTracks[field_0x78[i]];
                            int next = i + 1;
                            if ((other->mFlags & 0x80000) && other->mActive == 1) {
                                if (next < mFirstOverlayTrack - 1) {
                                    other->mFlags = (other->mFlags & 0x3fffffff) | (next << 30);
                                    field_0x78[next] = other->mIndex;
                                } else {
                                    DeactivateTrack(other);
                                }
                            } else {
                                field_0x78[next] = -1;
                                other->mFlags = 0;
                                field_0x74--;
                                for (u32 j = i; j <= (u32)field_0x74 - 1; j++) {
                                    if (field_0x78[j + 1] != -1) {
                                        field_0x78[j] = field_0x78[j + 1];
                                        EACTrack *moved = TrackAt(this, field_0x78[j]);
                                        moved->mFlags = (moved->mFlags & 0x3fffffff) | (j << 30);
                                        field_0x78[j + 1] = -1;
                                    }
                                }
                            }
                        }
                        found->mFlags &= 0x3fffffff;
                        field_0x78[0] = found->mIndex;
                        field_0x74++;
                    }
                } else {
                    found->mFlags = (found->mFlags & ~0x20000) | 0x4000000;
                }
                found = FreeMainTrack(this);
            }
        } else {
            found = FreeMainTrack(this);
        }
    }
    bool loaded = anim != 0;
    found->mAnim = anim;
    if (!loaded) {
        DeactivateTrack(found);
        if (old)
            *old = 0;
        return found;
    }
    found->mActive = 0;
    found->mFlags = track | 0x40000;
    if (main == true) {
        found->mFlags |= 0x20000;
        mMainTrack = found->mIndex;
    }
    *(EAnimSettings *)found = found->mAnim->mSettings;
    found->mFrameFunc = 0;
    found->mNodeFunc = 0;
    found->field_0x4c = 0.0f;
    found->mFrame = 0.0f;
    found->mLastFrame = -1.0f;
    found->mSetFrame = _framecount - 1;
    found->field_0x58 = -1.0f;
    found->mSpeed = 1.0f;
    found->mPhaseLock = -1;
    found->mPhaseLockOffset = 0.0f;
    found->mComplete = false;
    found->mBlendMode = 0;
    found->mBlendAge = 0.0f;
    found->field_0xc8 = id;
    found->mIntensity = 0.0f;
    found->mBlendFactors = 0;
    found->mScale = 1.0f;
    if (track == 2)
        found->field_0x11 = 0;
    if (mNodeInfo) {
        if (found->mAnim->mNodes.mCount != mNodeInfo->mNodeCount) {
            DeactivateTrack(found);
            if (old)
                *old = 0;
            return 0;
        }
        if (main)
            SetTrackIntensity(found, found->field_0x4, true);
    }
    if (old) {
        if (outgoing && outgoing->mActive == 1)
            *old = outgoing;
        else
            *old = 0;
    }
    return found;
}

void EAnimController::SetProceduralTrack(eTrackFlags track, ProceduralFunc func, NodeFunc nodeFunc,
    void *context)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (!found)
        return;
    if (found->mFrameFunc == func && found->mNodeFunc == nodeFunc) {
        found->mContext = (u32)context;
        return;
    }
    DestroyStreams(found);
    found->mAnim = 0;
    found->mFrameFunc = func;
    found->mNodeFunc = nodeFunc;
    found->mContext = (u32)context;
    found->field_0x4c = 0.0f;
    found->mFrame = 0.0f;
    found->mSpeed = 1.0f;
    found->field_0x0 = 1.0f;
    found->mBlendMode = 0;
    found->mBlendAge = 0.0f;
    found->mStreams = 0;
    found->mMorphStreams.Deallocate();
    found->mIntensity = 1.0f;
    found->mFlags = track;
    found->mPhaseLock = -1;
    found->mPhaseLockOffset = 0.0f;
    found->mBlendFactors = 0;
    found->field_0xc8 = 0;
    found->mActive = 0;
    SetTrackActive(found, true);
}

void EAnimController::StopTrack(eTrackFlags track)
{
    DeactivateTrack(TrackFromFlags(this, track));
}

// Moves the intensity one frame on: along a Hermite curve, or part of the way to the end each frame.
void EAnimController::BlendTrackIntensity(EACTrack *track)
{
    f32 intensity = track->mIntensity;
    if (track->mBlendMode == 1) {
        track->mBlendAge += _dt * field_0x5c / track->field_0x78;
        track->mBlendAge = Clamp01(track->mBlendAge);
        f32 t = track->mBlendAge;
        f32 a = track->field_0x7c;
        f32 b = track->field_0x80;
        f32 part = (-2.0f + b + a) * t * t * t + (3.0f - b - 2.0f * a) * t * t + a * t;
        part = Clamp01(part);
        intensity = track->mBlendFrom + (track->mBlendTo - track->mBlendFrom) * part;
    } else if (track->mBlendMode == 2) {
        track->mBlendAge += _dt * field_0x5c / track->field_0x78;
        track->mBlendAge = Clamp01(track->mBlendAge);
        intensity = track->mIntensity + track->mBlendAge * (track->mBlendTo - track->mIntensity);
        intensity = Clamp01(intensity);
        if (__builtin_fabsf(track->mBlendTo - intensity) < track->field_0x68)
            intensity = track->mBlendTo;
    }
    if (intensity == track->mBlendTo) {
        track->mBlendMode = 0;
        track->mBlendAge = 0.0f;
    }
    SetIntensity(track, intensity, false);
}

void EAnimController::RestartTrack(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1) {
        found->mFrame = 0.0f;
        found->field_0x4c = 0.0f;
        found->mComplete = false;
        for (ERedBlackTreeNode *node = found->mLockedTracks.Head(); node;
             node = ERedBlackTree::Next(node)) {
            EACTrack *locked = (EACTrack *)ERedBlackTree::GetValue(node);
            locked->mFrame = SlavePos(locked, found);
        }
    }
}

u32 EAnimController::GetTrackAnimId(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1 && found->mAnim)
        return found->mAnim->field_0x8;
    return 0;
}

void EAnimController::SetTrackIntensity(eTrackFlags track, f32 intensity)
{
    if (intensity < 0.0f)
        intensity = 0.0f;
    if (intensity > 1.0f)
        intensity = 1.0f;
    if (intensity < 0.0f)
        intensity = 0.0f;
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        SetTrackIntensity(found, intensity, true);
}

f32 EAnimController::GetTrackIntensity(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        return found->mIntensity;
    return 0.0f;
}

f32 EAnimController::GetTrackSpeed(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        return found->mSpeed;
    return 0.0f;
}

void EAnimController::SetTrackBlendSmooth(eTrackFlags track, f32 to, f32 time, f32 a)
{
    SetBlendSmooth(this, TrackFromFlags(this, track), to, time, a);
}

void EAnimController::SetTrackFrame(eTrackFlags track, f32 frame, bool a)
{
    SetFrame(TrackFromFlags(this, track), frame, a);
}

void EAnimController::SetTrackBlendFactors(eTrackFlags track, f32 *factors)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        found->mBlendFactors = factors;
}

void EAnimController::SetTrackBlendFactors(EACTrack *track, f32 *factors)
{
    if (track && track->mActive == 1)
        track->mBlendFactors = factors;
}

int EAnimController::GetTrackFrameCount(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1 && found->mAnim)
        return found->mAnim->field_0x18;
    return 0;
}

f32 EAnimController::GetTrackFrame(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        return found->mFrame;
    return 0.0f;
}

f32 EAnimController::GetTrackPos(eTrackFlags track)
{
    return Pos(TrackFromFlags(this, track));
}

void EAnimController::SetTrackPos(eTrackFlags track, f32 pos, bool a)
{
    SetPos(TrackFromFlags(this, track), pos, a);
}

bool EAnimController::IsTrackAnimComplete(eTrackFlags track)
{
    EACTrack *found;
    if (track & 0x200ff) {
        found = (ExecutingFlags() & 0x20000) ? &mTracks[mMainTrack] : 0;
    } else {
        int index = OverlayTrackIndex(this, track);
        found = index != -1 ? &mTracks[index] : 0;
    }
    if (found && (found->mFlags & track) && found->mActive == 1)
        return found->mComplete;
    return true;
}

EACTrack *EAnimController::GetTrackAnimDef(eTrackFlags track)
{
    return TrackFromFlags(this, track);
}

void EAnimController::SetTrackSpeed(eTrackFlags track, f32 speed)
{
    SetSpeed(TrackFromFlags(this, track), speed);
}

EVec3 EAnimController::GetAnimRootNodeTrans(EACTrack *track)
{
    if (GetNodeCount()) {
        int place = track->mAnim->mNodes.mData[0].field_0xc;
        if (place) {
            if (place > 0)
                return *(EVec3 *)&track->mAnim->field_0x50[place];
            return track->mStreams[0].field_0x8->GetFrame(track->mFrame);
        }
    }
    return EVec3(0.0f);
}

// Where the bone rests, carried by its matrix now.
EVec3 EAnimController::CalcNodePos(int node)
{
    if (node < 0 || node >= GetNodeCount())
        return EVec3(0.0f, 0.0f, 0.0f);
    const EMat4 &mat = *GetNodeMatrix(node);
    return mat * (Character(this)->mNodes[node].field_0x10 * (1.0f / mModelScale));
}

void EAnimController::CalcNodeBindPoseInv(int node, EMat4 &mat)
{
    mat.Id();
    if (node < 0 || node >= GetNodeCount())
        return;
    ERCharacter *character = Character(this);
    if (character && character->mNodes.mData) {
        ECharacterNode &info = character->mNodes[node];
        if (info.field_0xb0) {
            mat.Translate(-info.field_0x10);
        } else {
            mat = info.field_0x70;
            mat.PreTranslate(-info.field_0x10);
        }
    }
}

// The node's matrix without the model's scale. Name ours.
static inline void UnscaledMatrix(EAnimController *controller, int node, EMat4 &mat)
{
    if (node < 0 || node >= controller->GetNodeCount()) {
        mat.Id();
        return;
    }
    if (controller->mNodeMatrices)
        mat = controller->mNodeMatrices[node];
    else
        mat.Id();
    if (controller->mModelScale != 1.0f)
        mat.PreScale(1.0f / controller->mModelScale);
}

// CalcNodeBindPose's work without its test of the index. Name ours.
static inline void BindPose(EAnimController *controller, int node, EMat4 &mat)
{
    ERCharacter *character = Character(controller);
    if (character && character->mNodes.mData) {
        ECharacterNode &info = character->mNodes[node];
        if (info.field_0xb0) {
            mat.Translate(info.field_0x10);
        } else {
            mat = info.field_0x30;
            mat.PostTranslate(info.field_0x10);
        }
    } else {
        mat.Id();
    }
}

void EAnimController::CalcNodeOrient(int node, EMat4 &mat)
{
    if (node < 0 || node >= GetNodeCount()) {
        mat.Id();
        return;
    }
    EMat4 world;
    UnscaledMatrix(this, node, world);
    EMat4 pose;
    BindPose(this, node, pose);
    EMat4 result;
    result.Mult4x4(pose, world);
    mat = result;
}

void EAnimController::SetTrackActive(EACTrack *track, bool active)
{
    if (track->mActive == active) {
        if (!active) {
            if (track->mFlags & 0x80000)
                RemoveOutgoing(track);
            track->mFlags = 0;
        }
        return;
    }
    if (!active) {
        if ((track->mFlags & 0x60000) == 0x20000)
            StopTracks();
        DeactivateTrack(track);
    } else if (track->mAnim) {
        DestroyStreams(track);
        CreateStreams(track);
    }
    track->mActive = active;
}

// 87 of 102 words line up. All that differs is the branch for a node without a twin: the game adds
// the axis to two copies of the pointer, one to load and one to store. Tried: an index, two
// pointers, a reference, a pointer moved on, and the first branch's shape.
#ifdef NON_MATCHING
// As TrackAt, for a pose. Name ours.
static inline EACNodeState *NodeAt(EACNodeState *nodes, u32 index)
{
    return (EACNodeState *)(index * sizeof(EACNodeState) + (u32)nodes);
}

void EAnimController::MirrorBones(EACNodeState *nodes)
{
    EACNodeState temp;
    for (ERedBlackTreeNode *node = field_0x80.Head(); node; node = ERedBlackTree::Next(node)) {
        u32 left = node->mKey;
        u32 right = ERedBlackTree::GetValue(node);
        if (left != right) {
            EACNodeState *a = NodeAt(nodes, left);
            temp = *a;
            EACNodeState *b = NodeAt(nodes, right);
            *a = *b;
            *b = temp;
            f32 *posA = &a->mPosition.x;
            f32 *posB = &b->mPosition.x;
            posA += field_0x8c;
            *posA = -*posA;
            posB += field_0x8c;
            *posB = -*posB;
            for (int i = 0; i < 3; i++) {
                if (i != field_0x8c) {
                    (&a->mRotation.x)[i] = -(&a->mRotation.x)[i];
                    (&b->mRotation.x)[i] = -(&b->mRotation.x)[i];
                }
            }
        } else {
            EACNodeState *a = NodeAt(nodes, left);
            f32 *from = &a->mRotation.x;
            f32 *to = &a->mRotation.x;
            to += field_0x8c;
            from += field_0x8c;
            to[4] = -from[4]; // the position, one of its three
            for (int i = 0; i < 3; i++) {
                if (i != field_0x8c)
                    (&a->mRotation.x)[i] = -(&a->mRotation.x)[i];
            }
        }
    }
}
#endif

// Bit 2 of the flags: some bone has been moved or turned by hand.
void EAnimController::UpdateEnableBoneTranslationFlag()
{
    ERedBlackTreeNode *node;
    bool moved = false;
    for (node = field_0x90.Head(); node; node = ERedBlackTree::Next(node)) {
        if (Mag(*(EVec3 *)ERedBlackTree::GetValue(node)) > 0.0f) {
            moved = true;
            goto done1;
        }
    }
done1:
    if (moved) {
        mFlags |= 4;
        return;
    }
    for (node = field_0x9c.Head(); node; node = ERedBlackTree::Next(node)) {
        if (Mag(*(EVec3 *)ERedBlackTree::GetValue(node)) > 0.0f) {
            moved = true;
            goto done2;
        }
    }
done2:
    if (moved)
        mFlags |= 4;
    else
        mFlags &= ~4;
}

// 88 of 94 words line up: the game has the search's node in a1 and the track in a0, ours the other
// way round. Tried: a while loop, the track declared outside, the search as an inline function, a
// do-while around the load.
#ifdef NON_MATCHING
void EAnimController::FindAndBlendStaticallyBlendedTracks(EACTrack *track)
{
    EACTrack *blended = 0;
    for (ERedBlackTreeNode *node = track->mLockedTracks.Head(); node;
         node = ERedBlackTree::Next(node)) {
        EACTrack *locked = (EACTrack *)ERedBlackTree::GetValue(node);
        if (locked->mFlags & 0x4000000) {
            blended = locked;
            break;
        }
    }
    if (blended) {
        EACAttributeStates states(tempNodeStates[2], tempMorphWeightStates[2]);
        if (!(blended->mFlags & 0x10000000)) {
            if (blended->mActive == 1 && blended->mAnim && blended->mIntensity > 0.0f) {
                Animate(blended, states);
                if (blended->mFlags & 0x2000000)
                    MirrorBones(states.mNodes);
            } else if (blended->mNodeFunc) {
                blended->mNodeFunc(blended->mContext, blended, *(EMat4 *)0, Character(this),
                    mStates.mNodes);
            }
        }
        if (track->mFlags & 0x20000000) {
            if (!(blended->mFlags & 0x20000000))
                MirrorBones(states.mNodes);
        } else {
            if (blended->mFlags & 0x20000000)
                MirrorBones(states.mNodes);
        }
        BlendTrackAttributes(blended, states, mStates);
    }
}
#endif

// 208 of 254 words line up: the game keeps the address of tempNodeStates in fp for the whole loop,
// ours the flag the search tests. Tried: the search by goto, the outer loop as for, while and goto,
// the buffers as a local pointer before the loop and inside it.
#ifdef NON_MATCHING
// The outgoing main tracks, oldest first: each new pose is blended with the one before it, in two
// buffers that take turns. A third holds the pose of a track locked to it.
void EAnimController::ComputeBlendOutgoingTracks(EACAttributeStates &states, EACTrack *&last)
{
    int buffer = 0;
    int i = field_0x74 - 1;
    while (i >= 0) {
        if (field_0x78[i] == -1) {
            for (int j = field_0x74 - 1; j >= 0; j--) {
                if (field_0x78[j] == -1) {
                    for (u32 k = j; k < (u32)field_0x74 - 1; k++) {
                        if (field_0x78[k + 1] != -1) {
                            field_0x78[k] = field_0x78[k + 1];
                            EACTrack *moved = TrackAt(this, field_0x78[k]);
                            moved->mFlags = (moved->mFlags & 0x3fffffff) | (k << 30);
                            field_0x78[k + 1] = -1;
                        }
                    }
                    field_0x74--;
                }
            }
            i = field_0x74 - 1;
            continue;
        }
        EACAttributeStates now(tempNodeStates[buffer], tempMorphWeightStates[buffer]);
        EACTrack *track = &mTracks[field_0x78[i]];
        EACTrack *blended = 0;
        for (ERedBlackTreeNode *node = track->mLockedTracks.Head(); node;
             node = ERedBlackTree::Next(node)) {
            EACTrack *locked = (EACTrack *)ERedBlackTree::GetValue(node);
            if (locked->mFlags & 0x4000000) {
                blended = locked;
                break;
            }
        }
        bool animated = false;
        if (!(track->mFlags & 0x10000000)) {
            if (track->mActive == 1 && track->mAnim && track->mIntensity > 0.0f) {
                Animate(track, now);
                if (track->mFlags & 0x2000000)
                    MirrorBones(now.mNodes);
                animated = true;
            } else if (track->mNodeFunc) {
                track->mNodeFunc(track->mContext, track, *(EMat4 *)0, Character(this),
                    mStates.mNodes);
            }
        }
        if (animated) {
            if (blended) {
                EACAttributeStates other(tempNodeStates[2], tempMorphWeightStates[2]);
                if (!(blended->mFlags & 0x10000000)) {
                    if (blended->mActive == 1 && blended->mAnim && blended->mIntensity > 0.0f) {
                        Animate(blended, other);
                        if (blended->mFlags & 0x2000000)
                            MirrorBones(other.mNodes);
                    } else if (blended->mNodeFunc) {
                        blended->mNodeFunc(blended->mContext, blended, *(EMat4 *)0,
                            Character(this), mStates.mNodes);
                    }
                }
                if (track->mFlags & 0x20000000) {
                    if (!(blended->mFlags & 0x20000000))
                        MirrorBones(other.mNodes);
                } else {
                    if (blended->mFlags & 0x20000000)
                        MirrorBones(other.mNodes);
                }
                BlendTrackAttributes(blended, other, now);
            }
            if (last)
                BlendTrackAttributes(last, states, now);
        }
        states = now;
        last = track;
        i--;
        buffer = (buffer + 1) % 2;
    }
}
#endif

// The character's sphere, moved towards each clip's own by its intensity, then placed by `mat`.
void EAnimController::CalcVisibilitySphere(const EMat4 &mat, EBoundSphere &result)
{
    EBoundSphere sphere(*(EBoundSphere *)&Character(this)->field_0x20);
    if (GetNodeCount()) {
        for (int i = 0; i < mTrackCount; i++) {
            EACTrack *track = &mTracks[i];
            ERAnim *anim = track->mAnim;
            if (!anim)
                continue;
            f32 weight = track->mIntensity;
            if (weight < 0.0f)
                weight = 0.0f;
            if (weight > 1.0f)
                weight = 1.0f;
            if (weight < 0.0f)
                weight = 0.0f;
            if (weight == 0.0f)
                continue;
            EBoundSphere played(GetAnimRootNodeTrans(track));
            for (int axis = 0; axis < 3; axis++) {
                int bit = 1 << axis;
                if (track->field_0x8 & bit)
                    (&played.mCenter.x)[axis] = (&track->mRootTrans.x)[axis];
            }
            played.mRadius = *(f32 *)&anim->field_0x4c;
            if (track->field_0x8 & 0x100)
                played.Combine(sphere, played);
            Lerp(sphere.mCenter, sphere.mCenter, played.mCenter, weight);
            sphere.mRadius += __builtin_fabsf(weight) * (played.mRadius - sphere.mRadius);
        }
        sphere.mCenter += Character(this)->mNodes.mData[0].field_0x10;
    }
    f32 scale = mat.GetMaxScale();
    result.mCenter = sphere.mCenter * mat;
    result.mRadius = sphere.mRadius * scale;
}

void EAnimController::UpdateMirrorForTrack(eTrackFlags track, bool mirror)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1) {
        if (mirror)
            found->mFlags |= 0x20000000;
        else
            found->mFlags &= ~0x20000000;
    }
}

void EAnimController::UpdateTrackPhaseLockOffset(eTrackFlags track, f32 offset)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        found->mPhaseLockOffset = offset;
}

void EAnimController::IgnoreComputeThisFrame()
{
    int index;
    EACTrack *track = FirstTrack(index);
    if (track) {
        if (track->mIntensity < 1.0f)
            return;
        if (track->mFrame <= _dt * field_0x5c * track->mSpeed * track->field_0x0
            && !track->mComplete)
            return;
    }
    mLastComputeFrame[0] = _framecount;
}

EAnimController::~EAnimController()
{
    Deallocate();
}

void EAnimController::DeallocateNodes()
{
    if (field_0x20) {
        MainHeap()->Free(field_0x20);
        field_0x20 = 0;
    }
    if (field_0x24[0] || field_0x24[1]) {
        for (int i = 0; i < 2; i++) {
            MainHeap()->Free(field_0x24[i]);
            field_0x24[i] = 0;
        }
    }
    mNodeMatrices = 0;
    field_0x34 = -1;
}

int EAnimController::GetNonMainTrackFlagFromIndex(int index)
{
    if (index == mFirstOverlayTrack)
        return 0x100;
    if (index == mFirstOverlayTrack + 1)
        return 0x200;
    if (index == mFirstOverlayTrack + 2)
        return 0x400;
    if (index == mFirstOverlayTrack + 3)
        return 0x800;
    if (index == mFirstOverlayTrack + 4)
        return 0x1000;
    if (index == mFirstOverlayTrack + 5)
        return 0x2000;
    if (index == mFirstOverlayTrack + 6)
        return 0x4000;
    if (index == mFirstOverlayTrack + 7)
        return 0x8000;
    if (index == mFirstOverlayTrack + 8)
        return 0x10000;
    return 0;
}

void EAnimController::CalcOrientMatrix(const EVec3 &pos, const EVec3 &rotation, const EVec3 &scale,
    EMat4 &mat)
{
    mat.Scale(scale);
    if (rotation.x != 0.0f)
        mat.PostRotateX(rotation.x);
    if (rotation.y != 0.0f)
        mat.PostRotateY(rotation.y);
    if (rotation.z != 0.0f)
        mat.PostRotateZ(rotation.z);
    mat.PostTranslate(pos);
}

f32 EAnimController::GetSlavePos(EACTrack *slave, EACTrack *master)
{
    return SlavePos(slave, master);
}

void EAnimController::AnimateMorphChannels(EACTrack *track, EACAttributeStates &states)
{
    int count = track->mMorphStreams.mCount;
    states.field_0x4 = count > 0;
    ERAnim *anim = track->mAnim;
    for (int i = 0; i < count; i++) {
        f32 weight = 0.0f;
        int place = anim->mMorphChannels[i].mWeight;
        if (place) {
            if (place > 0)
                weight = anim->field_0x50[place];
            else if (track->mMorphStreams[i].mWeight)
                weight = track->mMorphStreams[i].mWeight->GetFrame(track->mFrame);
        }
        if (track->mScale != 1.0f)
            weight *= track->mScale;
        states.mMorphWeights[i] = weight * 2.0f;
    }
}

bool EAnimController::RunTimeBoneTranslation(EMat4 &mat, u32 node, bool reset)
{
    return TranslateBone(this, mat, node, reset);
}

void EAnimController::StopAllTracks()
{
    StopTracks();
}

void EAnimController::RemoveTrackFromOutgoingList(EACTrack *track)
{
    RemoveOutgoing(track);
}

void EAnimController::SetTrackAnim(eTrackFlags track, const char *name)
{
    SetTrackAnim(track, EResourceManager::CalcId(name, true), -1, -1.0f, 0);
}

void EAnimController::SetTrackIntensity(EACTrack *track, f32 intensity, bool stopBlend)
{
    SetIntensity(track, intensity, stopBlend);
}

void EAnimController::BlendAllOutgoingTracks(f32 to, f32 time, bool c)
{
    for (int i = 0; i <= mFirstOverlayTrack - 1; i++) {
        EACTrack *track = TrackAt(this, i);
        if (track->mActive == 1 && (track->mFlags & 0x80000) && track->mIntensity > 0.0f) {
            if (c) {
                if (track->mBlendMode == 0 || track->mBlendMode == 4)
                    SetTrackBlendSmooth(track, to, time, 0.01f);
            } else {
                if (track->mBlendMode == 0)
                    SetTrackBlendSmooth(track, to, time, 0.01f);
            }
        }
    }
}

void EAnimController::SetTrackBlend(EACTrack *track, f32 to)
{
    if (track && track->mActive == 1) {
        switch (track->mBlendType) {
        case 0:
            SetIntensity(track, to, true);
            break;
        case 1:
        case 2:
            SetTrackBlendSmooth(track, to, track->mBlendTime, track->field_0x24);
            break;
        }
    }
}

void EAnimController::SetTrackBlendSmooth(EACTrack *track, f32 to, f32 time, f32 a)
{
    SetBlendSmooth(this, track, to, time, a);
}

void EAnimController::SetTrackBlendHermite(EACTrack *track, f32 to, f32 time, f32 a, f32 b)
{
    if (track && track->mActive == 1 && to != track->mBlendTo) {
        f32 from = track->mIntensity;
        track->mBlendAge = 0.0f;
        track->mBlendMode = 1;
        track->field_0x7c = a;
        track->field_0x80 = b;
        track->mBlendFrom = from;
        track->mBlendTo = to;
        time *= fabsf(from - to);
        if (time == 0.0f) {
            SetIntensity(track, to, true);
        } else {
            track->field_0x78 = time;
            if (to != 0.0f)
                SetTrackActive(track, true);
        }
    }
}

void EAnimController::SetTrackPhaseLock(EACTrack *track, EACTrack *to, f32 offset)
{
    if (track && track->mActive == 1) {
        if (track->mPhaseLock != -1)
            mTracks[track->mPhaseLock].mLockedTracks.Remove(track->mIndex);
        if (to) {
            to->mLockedTracks.Insert(track->mIndex, (u32)track, false);
            track->mPhaseLock = to->mIndex;
        } else {
            track->mPhaseLock = -1;
        }
        track->mPhaseLockOffset = offset;
    }
}

f32 EAnimController::GetTrackPos(EACTrack *track)
{
    return Pos(track);
}

void EAnimController::SetTrackPos(EACTrack *track, f32 pos, bool a)
{
    SetPos(track, pos, a);
}

void EAnimController::SetTrackSpeed(EACTrack *track, f32 speed)
{
    SetSpeed(track, speed);
}

void EAnimController::SetAllTrackSpeed(f32 speed)
{
    for (int i = 0; i < mTrackCount; i++) {
        EACTrack *track = TrackAt(this, i);
        if (track->mFlags & 0x8000000) {
            if (speed > 0.0f)
                track->mSpeed = -speed;
            else
                track->mSpeed = speed;
        } else {
            if (speed > 0.0f)
                track->mSpeed = speed;
            else
                track->mSpeed = -speed;
        }
    }
}

int EAnimController::VisibilityTestNoCompute(const EBoundSphere &sphere, E3DWindow *window)
{
    if (window)
        return window->Test(sphere);
    return 0;
}

void EAnimController::Draw(ERC *erc, ERModel *model, const EMat4 &mat)
{
    if (mAnimValid) {
        Compute(mat, _framecount);
        model->DrawHierarchical(erc, mNodeMatrices, mStates.mNodes, GetNodeCount());
    }
}

void EAnimController::SetVertexMorphWeights(ERC *erc) const
{
    erc->VertexMorphWeightsList(mStates.mMorphWeights);
}

int EAnimController::GetNodeChildrenSize(u32 node)
{
    if (node >= (u32)GetNodeCount())
        return 0;
    ERCharacter *character = Character(this);
    if (character && character->mNodes.mData)
        return character->mNodes[node].mChildren.mCount;
    return 0;
}

int EAnimController::GetNodeChildNodeIdx(u32 node, u32 child)
{
    if (node >= (u32)GetNodeCount())
        return 0;
    ERCharacter *character = Character(this);
    if (character && character->mNodes.mData)
        return character->mNodes[node].mChildren[child];
    return 0;
}

int EAnimController::GetNodeParentIdx(u32 node)
{
    if (node >= (u32)GetNodeCount())
        return -1;
    ERCharacter *character = Character(this);
    if (character && character->mNodes.mData)
        return character->mNodes[node].field_0x0;
    return -1;
}

void EAnimController::CalcNodeBindPose(int node, EMat4 &mat)
{
    mat.Id();
    if (node < 0 || node >= GetNodeCount())
        return;
    ERCharacter *character = Character(this);
    if (character && character->mNodes.mData) {
        ECharacterNode &info = character->mNodes[node];
        if (info.field_0xb0) {
            mat.Translate(info.field_0x10);
        } else {
            mat = info.field_0x30;
            mat.PostTranslate(info.field_0x10);
        }
    }
}

void EAnimController::Enable(bool enable, const EMat4 &mat)
{
    if ((((int)mFlags >> 1) & 1) == enable)
        return;
    if (enable) {
        mFlags |= 2;
    } else {
        u32 size = GetNodeCount() * sizeof(EMat4);
        Compute(mat, _framecount);
        if (!field_0x20)
            field_0x20 = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
        if (field_0x20) {
            memcpy(field_0x20, mNodeMatrices, size);
            mNodeMatrices = (EMat4 *)field_0x20;
            mFlags &= ~2;
        }
    }
}

void EAnimController::SetTrackScale(EACTrack *track, f32 scale)
{
    if (scale <= 0.0f)
        return;
    if (track && track->mActive == 1)
        track->mScale = scale;
}

void EAnimController::UnsetAllTrackCleanup(u32 mask)
{
    for (int i = 0; i < mTrackCount; i++) {
        EACTrack *track = TrackAt(this, i);
        if (track->field_0x40 & mask)
            track->mCleanup = 0;
    }
}

void EAnimController::SetTrackCleanup(EACTrack *track, void (*cleanup)(u32, u32), u32 a, u32 b)
{
    if (track) {
        track->mCleanup = cleanup;
        track->field_0x3c = a;
        track->field_0x40 = b;
    }
}

void EAnimController::AvoidInitialization(int index, EACTrack *track)
{
    int count = GetNodeCount();
    if (count == 0)
        return;
    if (index != -1 && track->mAnim && track->mIntensity == 1.0f && !track->mBlendFactors)
        return;
    EACNodeState *state = mStates.mNodes;
    do {
        state->Init();
        state++;
    } while (--count);
}

bool EAnimController::IsMirrorNeeded()
{
    for (int i = 0; i < mFirstOverlayTrack; i++) {
        EACTrack *track = &mTracks[i];
        if (track->mActive && (track->mFlags & 0x20000000)) {
            if ((ExecutingFlags() & 0x30) && !(ExecutingFlags() & 0x20000000))
                return false;
            return true;
        }
    }
    return false;
}

EACTrack *EAnimController::GetFirstTrack(int &index)
{
    index = FirstTrackIndex();
    if (index == -1) {
        index = 0;
        return mTracks;
    }
    return &mTracks[index];
}

void EAnimController::BlendAllOverlayTracks(EACAttributeStates &states, const EMat4 &mat)
{
    int i = mFirstOverlayTrack;
    states.mNodes = tempNodeStates[0];
    states.mMorphWeights = tempMorphWeightStates[0];
    for (; i < mTrackCount; i++) {
        EACTrack *track = &mTracks[i];
        if (track->mFlags & 0x4000000)
            continue;
        bool blend = false;
        if (!(track->mFlags & 0x10000000)) {
            if (track->mActive == 1 && track->mAnim && track->mIntensity > 0.0f) {
                Animate(track, states);
                if (track->mFlags & 0x2000000)
                    MirrorBones(states.mNodes);
                blend = true;
            } else if (track->mNodeFunc) {
                track->mNodeFunc(track->mContext, track, mat, Character(this), mStates.mNodes);
            }
        }
        if (blend)
            BlendTrackAttributes(track, states, mStates);
    }
}

// 28 of 35 words line up. The game keeps a second copy of the count (v1) for the loop, and loads
// the 1 it compares with twice. The plain for loop with a break is the likely source, but it ends
// in a branch that tools/asm_filter.py refuses; so do the while and do-while shapes.
#ifdef NON_MATCHING
bool EAnimController::IsComputeNeeded(int &firstActive, int frame)
{
    if (mLastComputeFrame[0] == frame && !field_0x7c)
        return false;
    mLastComputeFrame[0] = frame;
    if ((((int)mFlags >> 1) & 1) == 0)
        return false;
    if (!mAnimValid)
        return false;
    int i;
    int count = mTrackCount;
    EACTrack *tracks = mTracks;
    for (i = 0; i < count; i++) {
        if (tracks[i].mActive == 1)
            break;
    }
    firstActive = i;
    return true;
}
#endif
