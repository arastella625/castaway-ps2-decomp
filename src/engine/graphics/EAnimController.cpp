#include "game/animation/SAnimator2.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EACNodeState.h"
#include "engine/graphics/ERC.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERCharacter.h"
#include "engine/resource/ERModel.h"
#include "game/level/EResourceManager.h"
#include "base/core/ERotDecomp.h"
#include "base/core/EVec3Decomp.h"
#include "base/core/EVisInfoDecomp.h"
#include "base/core/ScalarDecomp.h"
#include "base/core/engine/dependencies/EAHeap.h"

extern u32 _framecount; // 0x49FDB8
extern f32 _dt;         // 0x49FDC4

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

void EAnimController::ResumeTrack(eTrackFlags track)
{
    EACTrack *found = TrackFromFlags(this, track);
    if (found && found->mActive == 1)
        found->mFlags &= ~0x10000000;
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

void EAnimController::StopTrack(eTrackFlags track)
{
    DeactivateTrack(TrackFromFlags(this, track));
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
    bool found = false;
    ERedBlackTreeNode *entry = field_0x90.Find(node, 0);
    if (entry) {
        if (reset) {
            mat.Id();
            reset = false;
        }
        mat.PostTranslate(*(EVec3 *)ERedBlackTree::GetValue(entry));
        found = true;
    }
    entry = field_0x9c.Find(node, 0);
    if (entry) {
        if (reset)
            mat.Id();
        mat.PostTranslate(*(EVec3 *)ERedBlackTree::GetValue(entry));
        found = true;
    }
    return found;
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

// 45 of 70 words line up, and one constant causes most of the rest: EVec3Packed::Set(1.0f)'s bytes are 0xFFFF
// in the game (all but one, which is 0xFFFFFFFF there and here) and -1 in ours. Tried: s16, u16 and
// bit-field members, the value cast to int, u32, long and u16 first, and as an argument.
#ifdef NON_MATCHING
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
#endif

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
