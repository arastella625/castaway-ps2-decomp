#include "game/animation/SAnimator2.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ERC.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERCharacter.h"
#include "engine/resource/ERModel.h"
#include "game/level/EResourceManager.h"
#include "base/core/engine/dependencies/EAHeap.h"

extern u32 _framecount; // 0x49FDB8

// The skeleton is an ERCharacter: the header's NodeInfo is its node count alone.
static inline ERCharacter *Character(const EAnimController *controller)
{
    return (ERCharacter *)controller->mNodeInfo;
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

void EAnimController::StopAllTracks()
{
    for (int i = 0; i < mTrackCount; i++)
        DeactivateTrack(&mTracks[i]);
    field_0x74 = 0;
    if (field_0x78)
        field_0x78[0] = -1;
}

void EAnimController::RemoveTrackFromOutgoingList(EACTrack *track)
{
    int slot = track->mFlags >> 30;
    field_0x78[slot] = -1;
    if (slot <= mFirstOverlayTrack - 3) {
        int next = field_0x78[slot + 1];
        if (next != -1) {
            EACTrack *other = &mTracks[next];
            if (other != track) {
                DeactivateTrack(other);
            } else {
                other->mFlags = (other->mFlags & 0x3fffffff) | ((slot + 1) << 30);
                RemoveTrackFromOutgoingList(other);
            }
        }
    }
    field_0x74 = slot;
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
        model->DrawHierarchical(erc, mNodeMatrices, mNodeStates, GetNodeCount());
    }
}

void EAnimController::SetVertexMorphWeights(ERC *erc) const
{
    erc->VertexMorphWeightsList(mMorphWeights);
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

extern EACNodeState tempNodeStates[];   // 0x57B650
extern f32 tempMorphWeightStates[];     // 0x581DF0

void EAnimController::BlendAllOverlayTracks(EACAttributeStates &states, const EMat4 &mat)
{
    int i = mFirstOverlayTrack;
    states.mNodes = tempNodeStates;
    states.mMorphWeights = tempMorphWeightStates;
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
                track->mNodeFunc(track->mContext, track, mat, Character(this), mNodeStates);
            }
        }
        if (blend)
            BlendTrackAttributes(track, states, *(EACAttributeStates *)&mNodeStates);
    }
}

// 28 of 35 words line up. The game keeps a second copy of the count (v1) for the loop, and loads
// the 1 it compares with twice. The plain for loop with a break is the likely source, but it ends
// in a branch that tools/asm_filter.py refuses; so do the while and do-while shapes.
#ifdef NON_MATCHING
bool EAnimController::IsComputeNeeded(int &firstActive, int frame)
{
    if (mLastComputeFrame[0] == frame && !(&field_0x74)[2]) // 0x7c, past what the header declares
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
