#ifndef GAME_ANIMATION_SANIMATOR2_H
#define GAME_ANIMATION_SANIMATOR2_H

// The vtable stays an external symbol.
#pragma interface

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "common/eastl.h"
#include "base/core/EContainerStream.h"
#include "base/core/ENodeList.h"
#include "base/core/ERedBlackTree.h"
#include "engine/graphics/EACTrackStreams.h"
#include "engine/graphics/EAnimSettings.h"
#include "engine/resource/TRPtr.h"
#include "game/animation/AnimProps.h"

class StackElem;
class EResource;
class cXPerson;
class FTilePt;
class cXObject;
class ReconBuffer;
class ERC;
class EShader;
class IdleAnimateParam;
class AwarenessManager;
class AnimateNewParam;
class CasSimDescription;
class SmoothRouteInterpolator;
class REffectsAttachment;
struct EBoundSphere;

// Wii: AnimRef, an entry of the animation table. The first word is the clip's resource id.
class AnimRef {
public:
    u32 mId; // 0x0
};

// Wii: StdAnimIdx, an index into a Sim's table of standard clips. Only the locomotion ones are
// known, from the code that asks for them: 0x12 and 0x3B the low-motive walks, 0x14 walk, 0x15
// run, 0x49 and 0x4A a ghost's run and walk.
enum StdAnimIdx {
};
// Wii: the Sim's own clip for an index, and whether to mirror it.
// Not void: the code after a call leaves v0 alone (LoadSMOptionalMotionAnims).
long GetMiscAnimRef(cXPerson *person, int index, const AnimRef *&ref, bool &mirrored); // 0x1C0490
long GetObjectAnimRef(cXObject *object, cXPerson *person, int index, bool a, const AnimRef *&ref,
                     bool &mirrored);                                           // 0x1C05E8
long GetPersonStockAnimRef(cXPerson *person, int index, const AnimRef *&ref);    // 0x1E1498
long GetGlobalAnimRef(cXPerson *person, int index, const AnimRef *&ref);         // 0x1E1520
int GetStdAnimRef(cXPerson *person, StdAnimIdx index, const AnimRef *&ref, bool &mirrored); // 0x1C0238

// The library's, called for real: under their own names GCC turns fabsf into abs.s.
f32 CallFabsf(f32 x) __asm__("fabsf");   // 0x35D6E8
f32 CallFloorf(f32 x) __asm__("floorf"); // 0x35D708

// Wii: TileList, the tiles of a path.
class TileList : public eastl::vector<FTilePt, eastl::allocator> {
public:
    void FindNearestPoint(FTilePt *tile, int index); // 0x1CD6A8
    inline FTilePt *erase(FTilePt *position); // defined in SmoothRoute.cpp
};

// Wii: eTrackFlags, which of an EAnimController's tracks. 0x20000 is the main one.
enum eTrackFlags {
};

extern "C" int rand(); // 0x47DC18

// Wii: SAnimator, the animator interface: a destructor and 37 pure virtual functions, which
// SAnimator2 fills in. It has no data, so the vtable pointer that SAnimator2 inherits from it
// sits at offset 0 (GCC 2.95 puts a class's own vtable pointer after its own fields).
class SAnimator {
public:
    // The outfit enum GetCostumeName takes. 1 naked, 2 swimsuit, 4 marriage, 5 PJ, 6 workout,
    // 7 sci-fi jumpsuit, 8 yeti, 9 panda, 10 robot (from the names returned).
    enum OutfitS2C {
    };
    enum BoneIdx {
    };

    virtual ~SAnimator() {}
    virtual int Initialize(cXPerson *person) = 0;
    virtual void Render(int pass) = 0;
    virtual void Update() = 0;
    virtual void Reset() = 0;
    virtual void ResetSuits() = 0;
    virtual void SnapToGrid() = 0;
    virtual void ForceLocation() = 0;
    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param) = 0;
    virtual long TryIdleAnimate(StackElem *elem, IdleAnimateParam *param) = 0;
    virtual long TryChangeSuit() = 0;
    virtual void SetAnimDisplacements(f32 x, f32 y, f32 direction) = 0;
    virtual void BeginFollow(f32 distance) = 0;
    virtual long FollowOneStep() = 0;
    virtual int EndFollow() = 0;
    virtual bool IsFollowing() = 0;
    virtual bool IsInterruptable() = 0;
    virtual int DequeueAnimEvent(int *event) = 0;
    virtual void ReconStream(ReconBuffer *buffer, int mode) = 0;
    virtual void ResetCensorship() = 0;
    virtual void SetPixelated(int pixelated) = 0;
    virtual void Dress(const PropRef *prop) = 0;
    virtual bool PreloadDress(const PropRef *prop) = 0;
    virtual void Undress(const PropRef *prop) = 0;
    virtual void GetCarryHandPosAndDir(EVec3 &pos, EVec3 &dir, EMat4 &mat, u32 hand) = 0;
    virtual void DrawProps(ERC *erc, bool a, EShader *shader) = 0;
    virtual void DrawCensor(ERC *erc) = 0;
    virtual void GetBonePos(BoneIdx bone, EVec3 &pos) = 0;
    virtual EVec3 &GetPos() = 0;
    virtual void GetBonePosAndDirForParticle(u32 bone, EMat4 &mat) = 0;
    virtual void AttachParticleEffect(u32 effect, u32 bone, int a) = 0;
    virtual void DetachParticleEffect(u32 effect, u32 bone, int a) = 0;
    virtual int StartParticleEffectFromEdithPrimitive(u32 effect, u32 bone) = 0;
    virtual void SetIdleInitialized(bool initialized) = 0;
    virtual f32 GetRealDir() = 0;
    // Not void: cXPerson::SetAwareOfObject keeps the vtable load in v1.
    virtual int SetAwareOfObject(cXObject *object) = 0;
    virtual int SetAwareOfObjectKilled(cXObject *object) = 0;
    virtual int ClearAwareOfObject(cXObject *object) = 0;
};

namespace Sim {
// Wii: Sim::NPC, a service NPC's description. Only the model id InitServiceNPC reads.
struct NPC {
    u32 pad_0x0[2];
    u32 mModelId;   // 0x08
};
}

// The operands of primitive 0x2c, Animate.
class AnimateNewParam {
public:
    s16 mAnim;    // 0x00  the animation; 0 turns it off
    u8 mEventLocal; // 0x02  where events go, if bit 5 of mFlags is set
    u8 mAnimType; // 0x03  bit 7 mirrored, the rest a behaviour above 3
    s8 mSource;   // 0x04  0 the object's animations, 1 the global ones, 2 the person's, 3 the
                  //       misc ones (resolveSkillForPrimitive). Name ours
    u8 mFlags;    // 0x05  bit 0 background, 1 backwards, 2 anim in parameter 0, 4 carry,
                  //       5 events to a local, 7 preload only
    s8 mTableIndex; // 0x06  Wii: IdleAnimateParam's GetAnimTableIndex; only 5 is tested
    u8 mSyncCombo; // 0x07  not 0: wait for the object the Sim is in step with. Name ours

    int GetBehavior() const
    {
        int behavior = 0;
        int group = mAnimType & 0x7f;
        if (group) {
            behavior = group + 3;
        } else {
            if (mFlags & 1)
                behavior |= 1;
            if (mFlags & 0x10)
                behavior |= 2;
        }
        return behavior;
    }
    int GetBackwards() const { return (mFlags >> 1) & 1; }
    int GetUsesStackVar() const { return (mFlags >> 2) & 1; }
    int GetMirrored() const { return mAnimType >> 7; }
};

// The operands of primitive 0x40, Idle. Wii's names for the class and its functions; the fields'
// are ours.
class IdleAnimateParam {
public:
    s16 mAnim;     // 0x00
    s8 mDecParam;  // 0x02  the parameter that holds the count
    s8 mSyncObject; // 0x03  above 0: wait for the object the Sim is in step with
    s8 mSource;    // 0x04  as AnimateNewParam's
    u8 mFlags;     // 0x05  bit 1 anim in a parameter, bit 4 the count is mLoops, bits 5 to 7 the
                   //       table index
    s8 mBehavior;  // 0x06  0 no wait, 1 count ticks, 2 count the animation's loops
    u8 mLoops;     // 0x07

    s8 GetBehavior() const { return mBehavior; }
    s8 GetDecParam() { return mDecParam; }
    u8 GetLiteralLoopCount() { return mLoops; }
    bool GetLoopsStoredInLiteralField() const { return (mFlags >> 4) & 1; }
    int GetBackwards() const { return mFlags & 1; }
    int GetUsesStackVarForAnimID() const { return (mFlags >> 1) & 1; }
    int GetUseAlgorithmicSelection() const { return (mFlags >> 2) & 1; }
    int GetUseIdleOverlays() const { return (mFlags >> 3) & 1; }
    // The game reads the halfword at 2, masks it and shifts it.
    s8 GetSyncObject() { return (*(s16 *)&mDecParam & 0xff00) >> 8; }
    int GetAnimTableIndex() const { return mFlags >> 5; }
};

// Wii: EACTrack, one clip being played. It starts with a copy of the clip's settings.
class EACTrack : public EAnimSettings {
public:
    void (*mFrameFunc)(u32, EACTrack *, class ERCharacter *, EVec3 &, EVec3 &); // 0x28
                        //       SetProceduralTrack's first callback
    void (*mNodeFunc)(u32, EACTrack *, const EMat4 &, class ERCharacter *,
        struct EACNodeState *); // 0x2c  SetProceduralTrack's second callback
    void (*mCleanup)(u32, u32); // 0x30  SetTrackCleanup sets this and the next two
    u32 mContext;       // 0x34
    u32 mFlags;         // 0x38  bit 1: UpdateWalkRunStyleForMovingTurns blends only such a track
    u32 field_0x3c;     // 0x3c
    u32 field_0x40;     // 0x40
    u32 mIndex;         // 0x44  its place in EAnimController::mTracks
    u32 mSetFrame;      // 0x48  _framecount when the position was last set by hand
    f32 field_0x4c;     // 0x4c
    f32 mFrame;         // 0x50  the position, in frames
    f32 mLastFrame;     // 0x54  where the last UpdateTrack left mFrame, or -1
    f32 field_0x58;     // 0x58
    f32 mSpeed;         // 0x5c
    f32 mIntensity;     // 0x60  0 to 1 (SetTrackIntensity)
    f32 field_0x64;     // 0x64
    f32 field_0x68;     // 0x68
    f32 mBlendAge;      // 0x6c  these four: SetTrackBlendHermite
    f32 mBlendFrom;     // 0x70
    f32 mBlendTo;       // 0x74
    f32 field_0x78;     // 0x78
    f32 field_0x7c;     // 0x7c
    f32 field_0x80;     // 0x80
    int mPhaseLock;     // 0x84  the track this one keeps in step with, or -1
    f32 mPhaseLockOffset; // 0x88
    TRPtr<class ERAnim> mAnim; // 0x8c  the clip
    EVec3 mRootTrans;   // 0x90  where frame 0 has the root node (CreateStreams)
    ERedBlackTree mLockedTracks; // 0x9c  the tracks in step with this one
    EACTrackNodeStreams *mStreams; // 0xa8  one for each node
    EACTrackMorphStreams mMorphStreams; // 0xac
    f32 *mBlendFactors; // 0xb8
    u8 mBlendMode;      // 0xbc  0 none, 1 Hermite, 2 smooth
    u8 pad_0xbd[3];     // 0xbd
    bool mComplete;     // 0xc0
    int mActive;        // 0xc4  Wii: a byte at 0xbe
    int field_0xc8;     // 0xc8
    f32 mScale;         // 0xcc

    EACTrack();         // 0x3ED010
};
STATIC_ASSERT(EACTrack_size, sizeof(EACTrack) == 0xd0);

// Wii: EACAttributeStates, where a track's pose goes.
struct EACAttributeStates {
    struct EACNodeState *mNodes; // 0x0
    bool field_0x4;              // 0x4  Wii: a byte
    f32 *mMorphWeights;          // 0x8

    EACAttributeStates() : mNodes(0), field_0x4(false), mMorphWeights(0) {}
    EACAttributeStates(struct EACNodeState *nodes, f32 *morphWeights)
        : mNodes(nodes), field_0x4(false), mMorphWeights(morphWeights) {}
};

// Wii: EACEventRange, the stretch of a track that one Update played. Field names ours.
struct EACEventRange {
    EACTrack *mTrack; // 0x0
    f32 mFrom;        // 0x4
    f32 mTo;          // 0x8
};

// Wii: EAnimController, an ESim's animation tracks. Past 0x64 the Wii's offsets are 3 to 8 less:
// its bools are bytes.
enum eAnimatedObjectType { kAnimatedObjectType0 }; // Wii's name

class EAnimController {
public:
    u32 mFlags;           // 0x00  bit 0 while the player controls the Sim
    u32 pad_0x4;          // 0x04
    int mMainTrack;       // 0x08  an index into mTracks, or -1
    EACAttributeStates mStates; // 0x0c  the pose Compute builds
    EMat4 *mNodeMatrices; // 0x18  Wii: GetNodeMatrices
    int field_0x1c;       // 0x1c
    void *field_0x20;     // 0x20  DeallocateNodes frees these three
    void *field_0x24[2];  // 0x24
    struct NodeInfo {     // name ours
        u8 pad_0x0[0x18];
        int mNodeCount;   // 0x18
        int GetSize() const { return mNodeCount; } // Wii: TArray's
    };
    TRPtr<NodeInfo> mNodeInfo; // 0x2c  Wii: a TRPtr<ERCharacter>
    int field_0x30;       // 0x30
    int field_0x34;       // 0x34
    int mLastComputeFrame[2]; // 0x38  -1 after ClearLastComputeFrame. Name ours
    int mFirstOverlayTrack; // 0x40  the tracks from here on are the ones flags 0x100 to 0x10000 name
    int mOverlayTrackCount; // 0x44  Init: 0, 1 or 9 by the kind of object. Name ours
    int mTrackCount;      // 0x48  the two together
    EACTrack *mTracks;    // 0x4c  0xD0 bytes each
    ENodeList mEvents;    // 0x50  the clips' events the last Update passed (ProcessEvents). Name ours
    f32 field_0x5c;       // 0x5c
    f32 mModelScale;      // 0x60  Wii: SetModelScaler
    bool field_0x64;      // 0x64  Compute clears it
    int mAnimValid;       // 0x68  UpdateAnimationValidity: there is a main track
    // Compute's last step, when it is set. Names ours.
    void (*mPostCompute)(u32, const EMat4 &, class ERCharacter *, EMat4 *); // 0x6c
    u32 mPostComputeContext; // 0x70
    int field_0x74;       // 0x74  not 0 while field_0x78 holds a track index
    s8 *field_0x78;       // 0x78
    bool field_0x7c;      // 0x7c  makes IsComputeNeeded say yes twice in one frame
    ERedBlackTree field_0x80; // 0x80
    u32 field_0x8c;       // 0x8c
    ERedBlackTree field_0x90; // 0x90
    ERedBlackTree field_0x9c; // 0x9c
    int field_0xa8;       // 0xa8
    int field_0xac;       // 0xac

    EAnimController();                 // 0x3ED128
    ~EAnimController();                // 0x403270
    // Wii's names.
    void Init(u32 skeleton, eAnimatedObjectType type, u32 a); // 0x3ED388
    static void CalcOrientMatrix(const EVec3 &pos, const EVec3 &rotation, const EVec3 &scale, EMat4 &mat); // 0x403470
    void Compute(const EMat4 &mat, u32 frame); // 0x3EED48
    // Wii's name; inlined on PS2 (CUnlockDisplayObject::Update).
    void SetPostComputeCallback(void (*callback)(u32, const EMat4 &, class ERCharacter *, EMat4 *),
                                u32 context)
    {
        mPostCompute = callback;
        mPostComputeContext = context;
    }
    void SetModelScaler(f32 scale) { mModelScale = scale; }
    // Wii's names, inlined on PS2 (the animators' Initialize).
    void SetRootTransBone(int bone) { field_0xa8 = bone; }
    void SetRootRotBone(int bone) { field_0xac = bone; }
    void SetMirrorAxis(u32 axis) { field_0x8c = axis; }
    void AddMirrorBonePair(u32 bone, u32 other) { field_0x80.Insert(bone, other, false); }
    void ClearLastComputeFrame()
    {
        mLastComputeFrame[1] = -1;
        mLastComputeFrame[0] = -1;
    }
    u32 GetTrackAnimId(eTrackFlags track); // 0x3F1458
    // Wii: a function, inlined on PS2 (CasSimRenderer::DoSoundEvents).
    bool ExecutingTrackIsLooping()
    {
        bool looping = false;
        if (mMainTrack != -1)
            looping = mTracks[mMainTrack].field_0x11 == 0;
        return looping;
    }
    void SetAllTrackSpeed(f32 speed); // 0x403FA0
    void SetTrackSpeed(EACTrack *track, f32 speed); // 0x403F40
    void Update(EVec3 *a, EVec3 *b, EVec3 scale); // 0x3EDC78
    void CalcNodeOrient(int node, EMat4 &mat); // 0x3F4668
    EMat4 *GetNodeMatrix(int node);            // 0x404108  Wii's name
    // Wii's names. The procedural track's two callbacks.
    typedef void (*ProceduralFunc)(u32, EACTrack *, class ERCharacter *, EVec3 &, EVec3 &);
    typedef void (*NodeFunc)(u32, EACTrack *, const EMat4 &, class ERCharacter *,
        struct EACNodeState *);
    void SetTrackAnim(eTrackFlags track, const char *name);                 // 0x4038E8
    void SetProceduralTrack(eTrackFlags track, ProceduralFunc func, NodeFunc nodeFunc,
        void *context);                                                     // 0x3F2C60
    void Enable(bool enable, const EMat4 &mat);                             // 0x404368
    void StopAllTracks();                                                   // 0x4037B0
    f32 GetTrackPos(eTrackFlags track);            // 0x3F3790
    f32 GetTrackPos(EACTrack *track);              // 0x403E80
    f32 GetTrackSpeed(eTrackFlags track);          // 0x3F26A0
    bool IsTrackValid(eTrackFlags track);          // 0x3ED7E8
    void SetTrackPos(eTrackFlags track, f32 pos, bool a); // 0x3F3940
    void SetTrackPos(EACTrack *track, f32 pos, bool a); // 0x403EC8
    EACTrack *SetTrackAnim(eTrackFlags track, u32 id, int a, f32 blendTime, EACTrack **old); // 0x3F19B0
    void SetTrackScale(EACTrack *track, f32 scale); // 0x404448
    void SetTrackBlendSmooth(eTrackFlags track, f32 to, f32 time, f32 a); // 0x3F2828
    void SetTrackBlendSmooth(EACTrack *track, f32 to, f32 time, f32 a); // 0x403C28
    void BlendAllOutgoingTracks(f32 a, f32 b, bool c); // 0x4039E8
    void ResumeTrack(eTrackFlags track); // 0x3EDAE0  undoes SuspendTrack; TurnOffAnim ends a carry with it
    void StopTrack(eTrackFlags track);  // 0x3F12D0
    bool IsTrackAnimComplete(eTrackFlags track); // 0x3F3B20
    void RestartTrack(eTrackFlags track); // 0x3F2ED8
    // Wii's names, in engine/graphics/EAnimController.cpp.
    void SuspendTrack(eTrackFlags track);               // 0x3ED950
    void SuspendTrack(EACTrack *track);                 // 0x403448
    void DeactivateTrack(EACTrack *track);              // 0x3F0B48
    void SetTrackIntensity(eTrackFlags track, f32 intensity); // 0x3F2340
    f32 GetTrackIntensity(eTrackFlags track);           // 0x3F2518
    void SetTrackFrame(eTrackFlags track, f32 frame, bool a); // 0x3F3120
    void SetTrackBlendFactors(eTrackFlags track, f32 *factors); // 0x3F32E8
    void SetTrackBlendFactors(EACTrack *track, f32 *factors);   // 0x403E60
    int GetTrackFrameCount(eTrackFlags track);          // 0x3F3470
    f32 GetTrackFrame(eTrackFlags track);               // 0x3F3608
    EACTrack *GetTrackAnimDef(eTrackFlags track);       // 0x3F3CC0
    void SetTrackSpeed(eTrackFlags track, f32 speed);   // 0x3F3E30
    void RemoveTrackFromOutgoingList(EACTrack *track);  // 0x403828
    void DeallocateNodes();                             // 0x4032F0
    int GetNonMainTrackFlagFromIndex(int index);        // 0x4033B0
    void SetTrackActive(EACTrack *track, bool active);  // 0x3F4828
    void Deallocate();                                  // 0x3ED248
    void Shutdown();                                    // 0x403390  Wii's name
    void SetGlobalSpeed(f32 speed) { field_0x5c = speed; } // Wii's name
    void CreateStreams(EACTrack *track);                // 0x3F0CF8
    void DestroyStreams(EACTrack *track);               // 0x3F1188
    void ProcessEvents(TNodeList<EACEventRange *> &ranges, bool collect); // 0x3EE158
    EVec3 GetAnimRootNodeTrans(EACTrack *track);        // 0x3F4350
    void CalcNodeBindPoseInv(int node, EMat4 &mat);     // 0x3F4548
    void FindAndBlendStaticallyBlendedTracks(EACTrack *track); // 0x3F4C70
    void ComputeBlendOutgoingTracks(EACAttributeStates &states, EACTrack *&track); // 0x3F4DE8
    void UpdateMirrorForTrack(eTrackFlags track, bool mirror); // 0x3F51E0
    void UpdateTrackPhaseLockOffset(eTrackFlags track, f32 offset); // 0x3F5390
    void IgnoreComputeThisFrame();                      // 0x3F5518
    void AnimateMorphChannels(EACTrack *track, EACAttributeStates &states); // 0x4035C8
    bool RunTimeBoneTranslation(EMat4 &mat, u32 node, bool reset); // 0x4036C8
    void AvoidInitialization(int index, EACTrack *track); // 0x4045C8
    void ComputeMatrices(const EMat4 &mat);             // 0x3F0A48
    void ComputeNonUniformScaleMatrices(const EMat4 &mat); // 0x3F0360
    void ComputeUniformScaleMatrices(const EMat4 &mat); // 0x3F0780
    // StopAllTracks' and RemoveTrackFromOutgoingList's bodies, which SetTrackActive and
    // DeactivateTrack inline. Names ours.
    void StopTracks()
    {
        for (int i = 0; i < mTrackCount; i++)
            DeactivateTrack(&mTracks[i]);
        field_0x74 = 0;
        if (field_0x78)
            field_0x78[0] = -1;
    }
    void RemoveOutgoing(EACTrack *track)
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
    void SetTrackIntensity(EACTrack *track, f32 intensity, bool stopBlend); // 0x403940
    void SetTrackBlend(EACTrack *track, f32 to);        // 0x403B38
    void SetTrackBlendHermite(EACTrack *track, f32 to, f32 time, f32 a, f32 b); // 0x403C98
    void SetTrackPhaseLock(EACTrack *track, EACTrack *to, f32 offset); // 0x403DB8
    void CalcVisibilitySphere(const EMat4 &mat, EBoundSphere &sphere); // 0x3F3FF8  Wii's name
    int VisibilityTestNoCompute(const EBoundSphere &sphere, class E3DWindow *window); // 0x404028
    void Draw(ERC *erc, class ERModel *model, const EMat4 &mat); // 0x404058
    void SetVertexMorphWeights(ERC *erc) const;         // 0x4040D0
    int GetNodeChildrenSize(u32 node);                  // 0x404188
    int GetNodeChildNodeIdx(u32 node, u32 child);       // 0x4041D8
    int GetNodeParentIdx(u32 node);                     // 0x404240
    void CalcNodeBindPose(int node, EMat4 &mat);        // 0x404290
    void UnsetAllTrackCleanup(u32 mask);                // 0x404488
    void SetTrackCleanup(EACTrack *track, void (*cleanup)(u32, u32), u32 a, u32 b); // 0x4044D0
    void Animate(EACTrack *track, EACAttributeStates &states); // 0x3EFA58
    void UpdateTrack(EACTrack *track, EVec3 &trans, EVec3 &rotation,
        TNodeList<EACEventRange *> &ranges);            // 0x3EE2E0
    void BlendTrackIntensity(EACTrack *track);          // 0x3F2A00
    f32 GetSlavePos(EACTrack *slave, EACTrack *master); // 0x403520
    void CalcTightBoundBox(const EMat4 &mat, struct EBound3 &box, bool *nodes); // 0x3EEFB8
    void AnimateSpecial(class ERAnim *anim, f32 frame, struct EACTrackNodeStreams *streams,
        struct EACNodeState *last, class EAnimNodeDataPos *data, struct EACNodeState &state); // 0x3EF130
    static void Blend(f32 amount, struct EACNodeState &to, const struct EACNodeState &from); // 0x3EFFC0
    static void Layer(f32 amount, struct EACNodeState &to, const struct EACNodeState &from); // 0x3F0148
    EVec3 CalcNodePos(int node);                        // 0x3F43F8
    void UpdateEnableBoneTranslationFlag();             // 0x3F4B78
    void MirrorBones(struct EACNodeState *nodes);       // 0x3F49E0
    void BlendTrackAttributes(EACTrack *track, const EACAttributeStates &from,
        EACAttributeStates &to);                        // 0x3EF548
    void BlendAllOverlayTracks(EACAttributeStates &states, const EMat4 &mat); // 0x404790
    bool IsComputeNeeded(int &firstActive, int frame);  // 0x404910
    bool IsMirrorNeeded();                              // 0x4044F0
    EACTrack *GetFirstTrack(int &index);                // 0x4046E0
    // SetTrackIntensity's body: SetTrackBlend and SetTrackBlendHermite inline it. Name ours.
    void SetIntensity(EACTrack *track, f32 intensity, bool stopBlend)
    {
        if (intensity < 0.0f)
            intensity = 0.0f;
        if (intensity > 1.0f)
            intensity = 1.0f;
        if (intensity < 0.0f)
            intensity = 0.0f;
        if (stopBlend) {
            track->mBlendMode = 0;
            track->mBlendFrom = intensity;
            track->mBlendTo = intensity;
        }
        track->mIntensity = intensity;
        if (intensity != 0.0f) {
            SetTrackActive(track, true);
            track->field_0x58 = -1.0f;
        } else {
            SetTrackActive(track, false);
        }
    }
    // Inlined in ComputeMatrices on the Wii; a function of its own on PS2. Name ours.
    void AllocateNodeMatrices();                        // 0x3EEF10
    // GetFirstTrack's search. Name ours.
    int FirstTrackIndex()
    {
        if (mMainTrack != -1 && mTracks[mMainTrack].mAnim)
            return mMainTrack;
        for (u32 i = 0; i < (u32)field_0x74; i++) {
            int index = field_0x78[i];
            EACTrack *track = &mTracks[index];
            if (track->mActive && track->mAnim)
                return index;
        }
        return -1;
    }
    // GetFirstTrack's body. Name ours.
    EACTrack *FirstTrack(int &index)
    {
        index = FirstTrackIndex();
        if (index == -1) {
            index = 0;
            return mTracks;
        }
        return &mTracks[index];
    }
    // Wii: functions, inlined on PS2.
    bool HasNodeInfo() const { return mNodeInfo != 0; }
    EMat4 *GetNodeMatrices() const { return mNodeMatrices; }
    bool IsEnabled() const { return ((int)mFlags >> 1) & 1; }
    int GetNodeCount() const
    {
        const NodeInfo *info = mNodeInfo;
        return info ? info->GetSize() : 0;
    }
    u32 ExecutingFlags() { return mMainTrack != -1 ? mTracks[mMainTrack].mFlags : 0; }
    // Wii's names.
    f32 GetGlobalSpeed() const { return field_0x5c; }
    EACTrack *GetMainTrack() { return mMainTrack >= 0 ? &mTracks[mMainTrack] : 0; }
    void SetPlayerControl(bool control)
    {
        if (control)
            mFlags |= 1;
        else
            mFlags &= ~1;
    }
};
STATIC_ASSERT(EAnimController_size, sizeof(EAnimController) == 0xB0);

// Wii: ESim, what draws a Sim. Only what the decompiled code reads.
class ESim {
public:
    u32 pad_0x0[0x44];        // 0x000
    EMat4 mOrient;            // 0x110  EIStaticModel's (Wii +0x100, GetOrient): DoAnimation
    u32 pad_0x150[0xb];       // 0x150
    EResource *mNPCModel;     // 0x17c  Wii +0x16C; InitServiceNPC swaps it for the NPC's model
    u32 pad_0x180[0x84];      // 0x180
    cXObject *mObject;        // 0x390  ISimInstance's (Wii: GetXOb)
    u32 pad_0x394[2];         // 0x394
    EAnimController mAnimController; // 0x39c
    u32 pad_0x44c[4];         // 0x44c
    u32 mLastHit[7];          // 0x45c  Wii: a RaycastLastHit, what the Sim last ran into
    u32 mSurface;             // 0x478  low four bits: the ground's kind (SAnimator2::GetSurfaceType). Wii +0x450
    u32 pad_0x47c[2];         // 0x47c
    f32 field_0x484;          // 0x484  below -1.75 puts the Sim in the water, above -1.55 out of it
    u32 pad_0x488[0xa7];      // 0x488
    cXPerson *mPerson;        // 0x724  Wii GetPerson
    class SimModelTSC6 *mSimModel; // 0x728  Wii +0x6F0. Name ours
    class EIStaticModel *mShadow; // 0x72c  Wii +0x6F4: InitShadow. Name ours
    EResource *field_0x730; // 0x730  InitModel loads it for an ordinary Sim
    int mPlumbBobState;       // 0x734  Wii +0x6FC: GetPlumbBobState
    u32 pad_0x738;            // 0x738
    f32 mPlumbBobTime;        // 0x73c  Wii +0x704: SetPlumbBobState clears it. Name ours
    EResource *mCursorModel;  // 0x740  DrawCursorHighLight's; InitModel loads it, and the one below. Names ours
    f32 mCursorTime;          // 0x744  since it last turned between its two sizes
    int mCursorFrom;          // 0x748  0 or 1, the size it comes from
    int mCursorTo;            // 0x74c  and the one it goes to
    EResource *field_0x750; // 0x750
    u32 pad_0x754;            // 0x754
    class ESpriteRender *mSkillMeterRenderer; // 0x758  Wii: SetSkillMeterRenderer
    class ESims3DHead *mHead; // 0x75c  Wii +0x724, made by InitNormalSim. Name ours
    u32 pad_0x760[2];         // 0x760
    int mPendingAnim;         // 0x768  Wii +0x730: CreateSkinAsync starts only at -1
    int field_0x76c;          // 0x76c  Wii +0x734: UpdateQueuedOperation waits for it to reach 0
    int mChangingSuit;        // 0x770  Wii +0x738, a byte: TryChangeSuit sets it while it waits
    u32 pad_0x774;            // 0x774
    int mDrawCurtain;         // 0x778  Wii +0x73a, a byte
    int mDrawSim;             // 0x77c  Wii +0x73b, a byte: DrawSim sets it. Name ours
    u32 pad_0x780[2];         // 0x780
    int mQueuedOperation;     // 0x788  Wii +0x73E, a byte: UpdateQueuedOperation clears it. Name ours
    int field_0x78c;          // 0x78c  Wii +0x73F, a byte: ServiceNpcOrderTableCallback draws the model when set
    int field_0x790;          // 0x790  Wii +0x740, a byte: InitNormalSim sets it
    int field_0x794;          // 0x794  Wii +0x741, a byte
    int field_0x798;          // 0x798  Wii +0x742, a byte
    int mModelLoaded;         // 0x79c
    int mUpdateModel;         // 0x7a0  Wii: a byte at 0x744, set by UpdateSimModel
    int field_0x7a4;          // 0x7a4  Wii +0x745, a byte

    int VisibilityTest(class E3DWindow &window); // 0x348BC0  EBaseInstance's slot
    int HasQueuedOperation() const;
    void CreateThumbnail(); // 0x322268  Wii's name
    cXObject *GetXOb() { return mObject; }
    // Wii: GetIsChangingOutfit, inlined on PS2 (PAZTarget::GetVariable).
    bool GetIsChangingOutfit() const { return mChangingSuit || mUpdateModel; }
    RaycastLastHit *GetLastHit() { return (RaycastLastHit *)mLastHit; }
    // Wii's names (game/unity), in src/game/ESim.cpp.
    bool IsPet();                    // 0x348978
    bool IsAdult();                  // 0x348930
    void DoAnimation();              // 0x348B68
    bool CreateSkinAsync();          // 0x348CA0
    void tProcessCommand(u32 cmd);   // 0x348CE8
    void UpdateQueuedOperation();    // 0x348D50
    // Their bodies as CUnlockDisplayObjectSim inlines them (game/CUnlockDisplayObject.cpp).
    inline void UpdateQueuedOperationInline();
    inline int HasQueuedOperationInline() const;
    void InitModel();                // 0x320230
    void InitShadow();               // 0x3203A0  these four too
    void InitAnimation();            // 0x3204C8
    void InitNormalSim();            // 0x320880
    bool TryCacheModel(bool a);      // 0x320B80
    bool ReadModelFromCache();       // 0x320AA0
    void UnloadRequiredAnimations(); // 0x320720
    bool IsMale();                   // 0x348950
    bool IsChimp();                  // 0x348998
    bool IsBoar();                   // 0x3489B8
    void ChangeClothing();           // 0x348EE8
    void DrawSim(bool draw);
    // Wii's names.
    static void ServiceNpcOrderTableCallback(class ELevelDrawData &data, struct EOrderTableData *entry); // 0x348A98
    void DrawSimAndNpcCommonItems(ERC *erc); // 0x3210D0
    void DrawCursorHighLight(ERC *rc, bool selected); // 0x321358  Wii's name
    void UpdateSimModel() { mUpdateModel = 1; } // Wii: a function, inlined on PS2
    void InitServiceNPC(const Sim::NPC *npc);
};

// Runs a Sim's animations: Wii SAnimator2, which fills in SAnimator and adds slots 38 to 71
// (PS2 vtable 0x4A86A8; slots 26 and 53 stay pure). The field offsets are PS2's; most are the
// Wii's plus 8 up to 0x1e0.
class SAnimator2 : public SAnimator {
public:
    // Wii: SAnimator2::eWalkRunStyle. 0 walk, 1 and 2 run, 3 and 4 use the clip's speed, 6 a
    // sidestep, 8 and 9 free move. The names of the values aren't known.
    enum eWalkRunStyle {
    };
    enum eIKBones {
    };
    enum eLocomotionState {
    };
    enum eFollowMode {
    };
    enum eAnimState {
    };

    u32 pad_0x4[0x23];   // 0x004
    cXPerson *mPerson;   // 0x090  Wii +0x88
    ESim *mESim;         // 0x094  Wii +0x8c
    // The tiles of the path being walked (Wii +0x90: UpdatePortalMode calls its size).
    TileList *mRoute;    // 0x098
    int mFollowMode;     // 0x09c  1 while the Sim follows a route (Wii +0x94)
    int mCurDestNode;    // 0x0a0  the index of the route node being walked to (Wii +0x98)
    int mFollowStage;    // 0x0a4  Wii: eFollowMode; 6 and above follow an object, not a route
    EVec3 mPos;          // 0x0a8  Wii +0xa0
    int mSnapToGrid;     // 0x0b4  Wii: a byte at 0xac
    u32 mPendingAnimID;  // 0x0b8  an animation being loaded, held by _animman (PendingAnimationLoaded)
    u32 mPendingLowMotiveAnim; // 0x0bc  an animation id held by _animman while bit 20 of mAnimFlags is set
    int mNumPendingAnims; // 0x0c0  above 0 outside a route, the Sim's time stops
    int mAnimState;      // 0x0c4
    f32 mRealDir;        // 0x0c8  Wii +0xc0
    f32 mTurnStartDir;   // 0x0cc  the facing when the last turn finished
    f32 field_0xd0;      // 0x0d0  what the turning clip leaves over, a second (initShuffleRotation)
    EVec3 mRenderPos;    // 0x0d4  Wii +0xcc: mPos with the ground's height. Name ours
    // A bit for each clip that has been measured: 0 to 4, 27 and 28 the walks and runs of
    // mClipVelocity, 8 and 19 plus a turn's size those of mTurnTimes. Names ours, all three.
    u32 mMeasuredClips;  // 0x0e0
    f32 mTurnTimes[2][11]; // 0x0e4  how long each turning clip lasts, by its size plus 5
    f32 mTurnRate;       // 0x13c  radians a second, by setRotationRateFromShuffleDir
    // Speeds measured from the walk and run clips by setMovementVelocityFromAnimation
    // (0x1060B8), in sixteenths of a tile per second: walk, run, the two alternates of those,
    // one unknown, then styles 3 and 4. docs/formats/locomotion.md.
    f32 mClipVelocity[7]; // 0x140
    int mDesiredAnimState; // 0x15c
    f32 field_0x160;     // 0x160  -10000 outside a follow
    f32 field_0x164;     // 0x164
    u32 pad_0x168[3];    // 0x168
    int mEventFrame;     // 0x174  the next frame whose events are to be processed
    f32 mAnimTime;       // 0x178
    f32 field_0x17c;     // 0x17c
    const AnimRef *mCurAnim; // 0x180  Wii: SetSkillName stores it
    const AnimRef *mFXAnim; // 0x184  the overlay clip, on track 0x8000. Name ours
    eastl::vector<int, eastl::allocator> mAnimEvents; // 0x188  events waiting for DequeueAnimEvent
    int field_0x198;     // 0x198
    // Negative once a clip has ended but events are left over: ProcessNoDequeueEvent hands the
    // tree one of them a call.
    int field_0x19c;     // 0x19c
    u32 pad_0x1a0[2];    // 0x1a0
    f32 mPlayRate;       // 0x1a8  the rate the tracks should play at
    f32 mAppliedPlayRate; // 0x1ac  the rate last given to the tracks
    f32 mPauseMultiplier; // 0x1b0
    int mWalkRunStyle;   // 0x1b4  eWalkRunStyle; smooth routes are turned off when it is 2
    int mOldWalkRunStyle; // 0x1b8
    f32 mSpeedRatio;     // 0x1bc  the speed over the style's full speed
    f32 mSpeed;          // 0x1c0
    int field_0x1c4;     // 0x1c4
    int field_0x1c8;     // 0x1c8
    int mIdleInitialized; // 0x1cc
    int mIdleState;      // 0x1d0  the person's idle state when the last idle was picked
    f32 field_0x1d4;     // 0x1d4  cleared when an idle is picked
    u32 pad_0x1d8;       // 0x1d8
    int mOutfit;         // 0x1dc  the outfit worn; TryChangeSuit waits for person data 2 to match
    EVec3 mCarryHandPos; // 0x1e0  bone 0 of GetBonePos
    EVec3 mCarryHandDir; // 0x1ec
    EVec3 mBone2Pos;     // 0x1f8
    EVec3 mBone3Pos;     // 0x204  the centre of the Sim's animated sphere
    s16 field_0x210;     // 0x210
    eastl::vector<EPropItem *, eastl::allocator> mProps; // 0x214
    int mMoodClip;       // 0x224  Wii +0x21c: the clip handleMoodAnimations holds. Name ours
    u32 field_0x228;     // 0x228
    f32 field_0x22c;     // 0x22c  handleWalkRunAnimation clears both outside a route walk
    int field_0x230;     // 0x230  and sets this one in it
    int mMinMovementIndex; // 0x234  Wii: GetMinMovementIndex; the route is smoothed from here on
    int mAnimating;      // 0x238
    u32 pad_0x23c[0x100]; // 0x23c
    ParticleTrees mParticles; // 0x63c  Wii +0x634
    ParticleTrees mFXParticles; // 0x648  used while bit 7 of mAnimFlags is set (Wii +0x640)
    // The main clip's id, until it ends. A clip that is started while mResume is set and has the
    // id in mResumeClip goes on from mEventFrame instead of the start. Names ours.
    u32 mMainClip;       // 0x654  Wii +0x64c
    u32 mResumeClip;     // 0x658
    int mResume;         // 0x65c
    int mCheckDrawCurtain; // 0x660  Wii: a byte at 0x655
    // UpdatePortalMode: 1 once the next-to-last path tile is outside the current room,
    // 2 after that tile is back inside (the Sim went through the door), 0 otherwise.
    s8 mPortalState;     // 0x664  Wii +0x656
    // The motive that is low enough to change the walk, 5 or 9, or 0 (shouldUseLowMotiveWalk).
    u8 mLowMotive;       // 0x665  Wii +0x657
    u8 mIdleMotive;      // 0x666  the motive whose idle LoadOptionalIdleAnim picks
    u8 mLongIdle;        // 0x667  the StdAnimIdx of the long idle being loaded
    u8 mIdleOverlay;     // 0x668  the StdAnimIdx of the idle overlay
    u8 pad_0x669[3];     // 0x669
    int mPortalModeDone; // 0x66c  Wii byte +0x65b; set once UpdatePortalMode has run
    int mAutoRun;        // 0x670  Wii byte +0x65c: UpdateNPCAutoRun does nothing without it
    CasSimDescription *mNonCostumedSimDescription; // 0x674  the Sim's own look while in a costume
    f32 field_0x678;     // 0x678
    int mBones[12];      // 0x67c  Wii: GetBoneIndex and SetBoneIndex
    // Bit 0 the player controls the Sim, 8 mirrored, 10 a carry suspended, 12 an idle overlay
    // runs, 16 the clip was swapped, 18 an impatient idle, 19 a long idle and 20 a low-motive
    // clip is loading, 22 and 25 the direct-control and route walks are loaded, 31 turns smooth
    // routes off.
    u32 mAnimFlags;      // 0x6ac
    u32 mIdleFlags;      // 0x6b0  bit 0: the idle overlay's clip is held
    AwarenessManager *mAwareness; // 0x6b4  Wii +0x6a0
    EACTrack *mMonitoredTrack; // 0x6b8  the track UpdateWalkRunMonitoredTrack blends
    SmoothRouteInterpolator *mSmoothRoute; // 0x6bc
    f32 mSmoothTurnRate; // 0x6c0
    int field_0x6c4;     // 0x6c4  setFollowDone sets it
    IKData *mIKData[4];  // 0x6c8  by eIKBones
    // How high the ground is under the four feet: front, one side, back, the other. ComputeOffset
    // takes the lower side (Wii +0x6c4; IsFrontBackLower, GetFootOrientation). Name ours.
    f32 mFootHeights[4]; // 0x6d8
    u32 mFootHits[4][0xc]; // 0x6e8  Wii: a RaycastLastHit each (UpdateRaycastElevations)
    EVec2 mRaycastPos;   // 0x7a8  where and facing which way the heights were last measured
    f32 mRaycastDir;     // 0x7b0
    // Wii: eLocomotionState. 1 while the Sim wades: smooth routes are off, and the standard clips
    // are swapped for others (GetLocomotionAnimIndex).
    int mLocomotionState; // 0x7b4
    f32 field_0x7b8;     // 0x7b8
    u32 pad_0x7bc[0xd];  // 0x7bc
    u32 mRoutingSlot[0x10]; // 0x7f0  Wii: a RoutingSlot
    u32 mInteraction[0x14]; // 0x830  Wii: an Interaction
    EBoneParticle *mWaterParticle; // 0x880  the wake, from "isWaterWake"

    // SAnimator's slots, in order.
    virtual ~SAnimator2();
    virtual int Initialize(cXPerson *person);
    virtual void Render(int pass);
    static void SetIsRaining(bool raining); // 0x11D480
    virtual void Update();
    virtual void Reset();
    virtual void ResetSuits();
    virtual void SnapToGrid();
    virtual void ForceLocation();
    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param);
    virtual long TryIdleAnimate(StackElem *elem, IdleAnimateParam *param);
    virtual long TryChangeSuit();
    virtual void SetAnimDisplacements(f32 x, f32 y, f32 direction);
    virtual void BeginFollow(f32 distance);
    virtual long FollowOneStep();
    virtual int EndFollow();
    virtual bool IsFollowing();
    virtual bool IsInterruptable();
    virtual int DequeueAnimEvent(int *event);
    virtual void ReconStream(ReconBuffer *buffer, int mode);
    virtual void ResetCensorship();
    virtual void SetPixelated(int pixelated);
    virtual void Dress(const PropRef *prop);
    virtual bool PreloadDress(const PropRef *prop);
    virtual void Undress(const PropRef *prop);
    virtual void GetCarryHandPosAndDir(EVec3 &pos, EVec3 &dir, EMat4 &mat, u32 hand);
    virtual void DrawProps(ERC *erc, bool a, EShader *shader);
    virtual void GetBonePos(SAnimator::BoneIdx bone, EVec3 &pos);
    virtual EVec3 &GetPos();
    virtual void GetBonePosAndDirForParticle(u32 bone, EMat4 &mat);
    virtual void AttachParticleEffect(u32 effect, u32 bone, int a);
    virtual void DetachParticleEffect(u32 effect, u32 bone, int a);
    virtual int StartParticleEffectFromEdithPrimitive(u32 effect, u32 bone);
    virtual void SetIdleInitialized(bool initialized);
    virtual f32 GetRealDir();
    virtual int SetAwareOfObject(cXObject *object);
    virtual int SetAwareOfObjectKilled(cXObject *object);
    virtual int ClearAwareOfObject(cXObject *object);

    // SAnimator2's own, slots 38 to 71.
    virtual int GetCurDestNode();
    virtual void StartDefaultIdle();
    virtual void AddProp(u32 id, bool a);
    virtual void RemoveProp(u32 index);
    virtual cXObject *GetAwareOfObject();
    virtual f32 GetZRotation();
    virtual f32 GetXRotation();
    virtual int rotateAnimation(f32 time, f32 desired, f32 delta);
    virtual void handleSitToIdleAnimation();
    virtual void handleMoodAnimations();
    virtual void PlayBySource(const char *source, s16 anim, int a);
    virtual void lockHandsUpCarryNodes();
    virtual void lockCarryArmNodes(f32 *weights, EACTrack *track);
    virtual void lockCarryArmNodes(f32 *weights, int a);
    virtual f32 GetTrackScaleVelocityFactor();
    virtual f32 GetMovementVelocityFromStyle(eWalkRunStyle style) = 0;
    virtual f32 GetMinWalkTurnRadius() const;
    virtual void UpdateSimDirection(f32 direction);
    virtual f32 GetWalkToRunDistance();
    virtual f32 GetRunToWalkDistance();
    virtual void setMovementVelocityFromAnimation();
    virtual void selectIdleOverlay();
    virtual StdAnimIdx selectRandomIdle();
    virtual void startCarry();
    virtual long CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
    virtual void SetFXNodeArrayBlendFactor(EACTrack *track);
    virtual bool IsPlayingSittingAnim();
    virtual bool IsSmoothRouteEnabled();
    virtual void GetAllIKBoneIndices(eIKBones bones, u32 &a, u32 &b, u32 &c);
    virtual f32 GetLeftRightMulFactorForRaycast();
    virtual f32 GetFrontBackMulFactorForRaycast();
    virtual f32 ComputeOffset();
    virtual void AdjustIKTargetHeight(IKData *data, EMat4 &mat);
    virtual void UpdateLocomotionState(eLocomotionState state);

    // Wii keeps these as functions; PS2 inlines them in DirectInteractor's.
    bool IsRouting() { return mFollowMode == 1; }
    int GetAnimState() { return mAnimState; }
    void SetDesiredAnimState(int state) { mDesiredAnimState = state; }
    // A change of more than an eighth of a turn drops field_0x678.
    void SetDesiredFacing(f32 facing)
    {
        if (-10000.0f != field_0x160) {
            f32 change = facing - field_0x160;
            while (change > 3.1415927f)
                change -= 6.2831855f;
            while (change < -3.1415927f)
                change += 6.2831855f;
            if (CallFabsf(change) > 0.3926991f)
                field_0x678 = -10000.0f;
        }
        field_0x160 = facing;
    }
    void SetCameraZoomRatio(f32 ratio) { field_0x164 = ratio; }

    int PendingAnimationLoaded(long &result, const AnimateNewParam *param);
    int GetMinMovementIndex() const { return mMinMovementIndex; }
    void EnableSmoothRoute();
    void DisableSmoothRoute();
    long resolveSkillForPrimitive(StackElem *elem, const IdleAnimateParam *param, const AnimRef *&ref, bool &second); // 0x1036E8
    long resolveSkillForPrimitive(StackElem *elem, const AnimateNewParam *param, const AnimRef *&ref, bool &second);
    void PreloadEvents(const AnimRef *ref);
    long PreloadOnly(bool &preloaded, const AnimateNewParam *param, const AnimRef *&ref, StackElem *elem);
    void UpdateAnimationValidity();
    void UpdateAnimationValidityInline()
    {
        int valid = 1;
        if (!mESim->mAnimController.GetMainTrack())
            valid = 0;
        mESim->mAnimController.mAnimValid = valid;
    }
    long BackgroundBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref);
    long FXAnimationBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
    long TurnOffAnim();
    // Wii: isAnimationDone, ShouldEndSkillTrack and clearSuspendedCarry, inlined on PS2.
    inline bool isAnimationDone();
    inline bool ShouldEndSkillTrack();
    inline void clearSuspendedCarry();
    inline void stopCarry(); // Wii: a function, inlined in updateCarryAnimation
    bool startSkill(const AnimRef *ref, bool backwards, u32 track, bool scaled, f32 time, bool mirrored); // 0x10BBD8
    int ProcessAnimatePrimitiveNotEntered(long &result, const AnimateNewParam *param, const AnimRef *&ref,
                                          StackElem *elem, bool a, bool mirrored);
    long ProcessDequeueEvent(const AnimateNewParam *param, int event, StackElem *elem);
    long ProcessNoDequeueEvent(const AnimateNewParam *param, int event, StackElem *elem);
    const char *GetCostumeName(SAnimator::OutfitS2C outfit);
    void UpdatePortalMode();
    void UpdateNPCAutoRun();       // 0x11EEE8
    void UpdateCheckDrawCurtain();
    void adjustAnimationPlayRates();
    int getPersonX();
    int getPersonY();
    static void DeallocateStaticAnimationElements(); // 0x10E268
    // Wii's names. The wall a ray from the camera meets first, and its distance; walls no nearer
    // than the last argument (squared) are left out.
    class EIWallPart *FindClosestWall(const EVec3 &dir, f32 &distance, class E3DWindow *window, f32 range); // 0x10DB80
    bool IsSimOccluded(class E3DWindow *window, EVec3 &pos);                                               // 0x10E138

    // UpdateNPCAutoRun's two halves, functions on the Wii, and the PS2's own copy of the second.
    inline bool UpdateNPCAutoRunState();
    inline void getWalkRunSkillIDInline(const AnimRef *&ref, bool &scaled);
    void getWalkRunSkillID(const AnimRef *&ref, bool &scaled); // 0x11ECF0
    void SetSkillName(const AnimRef *ref)
    {
        mCurAnim = ref;
        mEventFrame = 0;
        field_0x17c = 0.0f;
        mAnimFlags |= 0x10000;
    }
    StdAnimIdx GetLocomotionAnimIndex(StdAnimIdx index); // 0x1210E8
    void UpdateTrackScale(EACTrack *track, bool scaled); // 0x120F60
    // Wii's names.
    void getTurnSkillID(const AnimRef *&ref, int turn, bool &flipped, bool &mirrored); // 0x11EB50
    inline bool getIsLeftFootUp();
    // Wii: a function. The three free-move states and the three after them.
    bool IsDirectControlEnabled() { return mAnimState >= 9 && mAnimState <= 14; }
    inline EACTrack *StartSkill(const AnimRef *ref, u8 once);
    void handleRunStopAnimation();       // 0x1094C0
    // Wii: a function, inlined on PS2 (playFootprint). Index into the footstep sounds' names.
    inline int GetSurfaceType();
    void playFootprint(const char *text); // 0x107AF8
    void footstepEvent(const char *text); // 0x11FD20
    void eventHandler(const EAnimNote &note, int a, int b); // 0x10B530
    int shouldUseLowMotiveWalk();                        // 0x120A60
    void LoadSMOptionalMotionAnims();   // 0x11F518
    void LoadDCOptionalMotionAnims();   // 0x11F618
    void UnloadSMOptionalMotionAnims(); // 0x10ABF0
    void UnloadDCOptionalMotionAnims(); // 0x10AAC8
    void UnloadOptionalIdleAnim();      // 0x10A930
    void UnloadPendingLongIdleAnim();   // 0x11F718
    void CheckOptionalMotionAnimStatusOnStateChange(eAnimState state); // 0x10AD18
    void SetNextStateFromCompletedTurn(); // 0x11F1E8
    void ClearLowMotivePendingAnim();     // 0x11D6F0
    void SetPendingLowMotiveAnim(const AnimRef *&ref); // 0x11F398
    const AnimRef *LoadOptionalIdleAnim(bool &mirrored); // 0x10A7B0
    void clearImpatientIdleAnimation();   // 0x11F468
    void stopIdleOverlay();               // 0x11F290
    // Each of these is also inlined where the Wii calls it.
    inline void LoadDCOptionalMotionAnimsInline();
    inline void UnloadPendingLongIdleAnimInline();
    inline void ClearLowMotivePendingAnimInline();
    inline void SetPendingLowMotiveAnimInline(const AnimRef *&ref);
    inline bool MakeSureAllAnimEventsAreDoneInline(const AnimRef *ref, int &frame);
    f32 getDeltaDirFromDesiredDir(f32 direction); // 0x11E318
    inline f32 getDeltaDirInline(f32 direction);
    inline int shouldUseLowMotiveWalkInline();
    f32 getPersonZ();                    // 0x11DD90
    void setFirstFollowMode(eFollowMode mode); // 0x11DE48
    void advanceAlongNode(f32 &time);    // 0x106A10
    void moveTowardsDestination(f32 &time, EVec2 &destination); // 0x106EA0
    void UpdateWalkRunStyleForMovingTurns(); // 0x106AF8
    void UpdateWalkRunAnimation();       // 0x106C18
    void UpdateWalkRunMonitoredTrackOutOfLine(f32 intensity); // 0x11E678  Wii: UpdateWalkRunMonitoredTrack
    // Wii: functions, inlined on PS2 (moveTowardsDestination, UpdateWalkRunStyleForMovingTurns).
    inline f32 GetWalkRunIntensityRatio();
    inline f32 getUseSpeed(f32 speed, f32 stopTime, f32 distance, f32 time);
    inline void EnableWalkFade(u32 &flags, f32 distance, f32 speed, f32 time);
    inline f32 getAnimDuration(class ERAnim *anim);
    inline void setSideStepSpeedFromAnimation(const AnimRef *ref);
    inline void getSidestepSkillIDs(const AnimRef *&ref, const AnimRef *&side, f32 angle, bool &mirrored,
                                    bool &sideMirrored);
    inline f32 getSidestepIntensity();
    inline void initSidestep();
    inline void initWalkRun();
    inline void initWalkRunFadeOut();
    inline void getMotionCurveSkillID(const AnimRef *&ref, bool &scaled);
    inline void SetupWalkRunCurveBlendTrack(EACTrack *track);
    inline f32 setRotationRateFromShuffleDir(int shuffle, f32 delta);
    int getShuffleDirFromDeltaDir(f32 delta); // 0x11E260
    inline void getTurnSkillIDInline(const AnimRef *&ref, int turn, bool &flipped, bool &mirrored);
    inline f32 getDesiredDirInline();
    inline void setAwarenessFollowEndInline();
    static void TrackCleanup(u32 context, u32 flags); // 0x120F90  Wii's name, by handleTurnAnimation
    static f32 kMinWalkAnimDistance;     // 0x491E90
    static f32 s_censor_rect_Z_offset;   // 0x491E88, Wii's name
    f32 GetTurnRate();                   // 0x1063A0
    void UpdateSetTimeMultiplier();      // 0x1032D0
    int GetCurrentLocomotionState();     // 0x102F98
    void SpawnWaterParticleEffect();     // 0x1030B8
    void EndWaterParticleEffect();       // 0x11D538
    void updateMovementState();          // 0x1031D0
    void awarenessMove();                // 0x105DD0
    void moveAnimation();                // 0x105678
    void updateFreeMoveState();          // 0x102C20
    void SetPlayerControl(bool control); // 0x120BD0
    bool IsSimulatorControlled();        // 0x120B38
    void ProcessOverrideCarry(bool override); // 0x120EE8
    void GetCurrentSimSphere(EBoundSphere &sphere); // 0x121030
    void GetAnimSimSphere(EBoundSphere &sphere);    // 0x121090
    void removeAllProps();               // 0x10C6B8
    void cleanupParticles(ParticleTrees *particles);        // 0x10BAC8
    void cleanupParticlesDelayed(ParticleTrees *particles); // 0x10BA00
    void cleanupParticlesImmediate(ParticleTrees *particles); // 0x10BA60
    void updateParticles();              // 0x1079D8
    void procBoneParticleEvt(const AnimParticleData *data, anim::PropKind kind); // 0x10B800
    void _handleParticleEvent(const REffectsAttachment *attachment, anim::PropKind kind); // 0x11FB48
    void playRumble(const RumbleDataElement *rumble); // 0x11FC48
    void HandleIKEvent(const EAnimNote &note);        // 0x121178
    void initShuffleRotation(f32 delta); // 0x11DF60
    inline void setAwarenessFollowStart(f32 angle); // Wii: a function, inlined on PS2
    void setAwarenessFollowMiddle();     // 0x120800
    void setAwarenessFollowEnd();        // 0x120568
    void exitAwarenessFollow();          // 0x120920
    int StartAutoRun(f32 distance);      // 0x120C50
    inline void setFollowMiddle();
    inline void setFollowEnd();
    inline void setFollowDoneInline();
    inline void determineWalkRunStyleInline(f32 distance);
    void UpdateRaycastElevations();      // 0x10EB58
    inline bool GetOffSetForSocialMode(f32 &offset);
    inline bool IsIKEnabledInline();
    bool IsIKEnabled();                  // 0x121230
    bool IsLeftBoneLower();              // 0x121290
    // Wii: SAnimator2::eRaycastLocation, one of the four feet.
    enum eRaycastLocation {
    };
    EVec2 GetRaycastPosition(eRaycastLocation location); // 0x10E808
    // Wii: functions, inlined on PS2 (AdjustIKTargetHeight, DisableSmoothRoute).
    inline f32 GetSocialModeDelta();
    inline f32 GetIKLeftRightDelta();
    inline f32 GetIKFrontBackDelta();
    inline bool IsFrontBoneLower();
    inline bool IsLeftBoneLowerInline();
    inline void UpdateWalkRunMonitoredTrack(f32 intensity);
    void handleImpatientIdleAnimation(); // 0x10A618
    void updateCarryAnimation();         // 0x10C1D8
    void updateIKAnimation();            // 0x10E5A8
    void updateCensor();                 // 0x10C7D0
    // Wii: functions, inlined on PS2.
    EAnimController *GetAnimController() const { return &mESim->mAnimController; }
    EAnimController *GetAnimControllerOutOfLine() const; // 0x120CC8, the same body
    s8 GetPortalMode() { return mPortalState; }
    inline int getIndexOfPropID(u32 id);
    inline void checkParticleCleanup();
    inline void UpdateInline();
    inline int InitializeInline(cXPerson *person);
    void SetBoneIndex(int bone, int index) { mBones[bone] = index; }
    inline bool IsFrontBackLower();
    static void operator delete(void *block) { MainHeap()->Free(block); }

    static int s_bwallArrayDirty; // 0x491E94
    static void SetWallArrayDirty() { s_bwallArrayDirty = true; } // Wii's name, inlined on PS2
    static eastl::vector<class EIWallPart *, eastl::allocator> s_wallPartArray; // 0x50A910
    f32 GetSimTerrainOffset();           // 0x10EA28
    void processEvents(const AnimRef *ref, int frame, int count, bool mirrored, bool b); // 0x10B348
    bool MakeSureAllAnimEventsAreDone(const AnimRef *ref, int &frame); // 0x11FD40
    void stopCurAnim(bool restart);      // 0x10C0B8
    void setPersonDirection(f32 direction); // 0x11FDF0
    inline f32 getPersonDirectionInline();
    inline void CountBlendNodes();
    inline f32 GetMotiveMag(f32 motive);
    inline void setPersonDirectionInline(f32 direction);
    // Wii: functions, inlined on PS2 (awarenessMove, rotateAnimation).
    inline int followMoveToTurnUpdate(f32 &desired, f32 &delta, f32 time);
    inline int followStandToTurnUpdate(f32 &desired, f32 &delta, f32 time);
    int wearNormal();                    // 0x11FEC0
    int setNewModel(const char *name, bool a, bool b); // 0x11FF60
    int setJobModel();                   // 0x11FEA0
    int removeCostume();                 // 0x120168
    void updateRenderModels();           // 0x10C4B0
    void convertAnimationFormatToEngineFormat(const EVec3 &from, EVec3 &to); // 0x11F9F8
    static void InitStaticAnimationElements(); // 0x1210B8
    void PreloadBoneParticleEvent(const REffectsAttachment *attachment); // 0x11FAC0
    void endMoveAnimation();             // 0x1053D0
    void DetachMonitoredTrack();         // 0x11DDF8
    inline void DetachMonitoredTrackInline();
    long SelectAlgorithmicIdle(const AnimRef *&ref, bool &mirrored); // 0x103E60
    void UpdateProcessSkillEvents();     // 0x103370
    int endFollowDone();                 // 0x104BB8
    int followSidestepUpdate(f32 &direction, f32 &delta, f32 time); // 0x104E20
    // Wii: functions, inlined on PS2 (moveAnimation).
    inline void updateDesiredAndDeltaDir(f32 &desired, f32 &delta);
    inline int followMiddleUpdate(f32 &desired, f32 &delta, f32 time);
    inline int followDoneUpdate(f32 &desired, f32 &delta, f32 time);
    void SetMovingTurnRate(int count, f32 turn); // 0x105040  Wii's name
    void CheckCollision(EVec2 &from, EVec2 &to); // 0x108BC8
    void sidestepAlongNode(f32 &time);   // 0x106860
    f32 getDesiredDir();                 // 0x11E410
    inline void stopIdleOverlayInline();
    void handleSkillIdleAnimation();     // 0x1099A8
    void setAnimationState();            // 0x11E718
    inline void setAnimationStateInline();
    inline f32 getPersonZInline();
    void updateRenderAnimation();        // 0x107400
    void handleIdleAnimation();          // 0x109D20
    void handleWalkRunAnimation();       // 0x108238
    void handleSidestepAnimation();      // 0x107CE8
    void handleTurnAnimation();          // 0x10AE38
    void handleFreeMoveWalkRunAnimation(); // 0x108DE0
    void positionCharacter(EMat4 *mat);  // 0x491860
    inline long loadSkillAnim(const AnimRef *ref);
    inline void SetIdleAnimPlaybackParameters(EACTrack *track);
    void setFollowDone();                // 0x11DEC8
    int shouldUseLowMotiveIdle();        // 0x10C888
    f32 getDeltaDirFromShuffleDir(int shuffle); // 0x11EAA8
    inline void EndAutoRun();
// The game tests two bits of mAnimFlags with one 64-bit load at 0x6a8 (initWalkRun), which GCC does
// only in an aligned object, and the chimp's own fields start at 0x890, not 0x884.
} __attribute__((aligned(16)));

#endif
