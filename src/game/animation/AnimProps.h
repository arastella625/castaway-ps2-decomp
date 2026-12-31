#ifndef GAME_ANIMATION_ANIMPROPS_H
#define GAME_ANIMATION_ANIMPROPS_H

#include "common/types.h"
#include "base/core/ERedBlackTree.h"
#include "common/EString.h"
#include "common/EVec3.h"
#include "common/eastl.h"
#include "base/core/engine/dependencies/EAHeap.h"

class cXPerson;
class ERModel;
class EAnimController;
struct EQuat;
class EBoneParticle;
class Effect;
struct AttachmentNode;
struct EAnimNote;

// What a Sim's animation attaches to it: particles, models held in the hand, rumble. The small
// types SAnimator2 passes around. Field names without a Wii name are ours.

namespace anim {
// Wii: anim::PropKind. 0xb and below come from the clip's own list; 0x11 starts an effect and
// 0x12 stops it (AttachParticleEffect, DetachParticleEffect).
enum PropKind {
};
}

// Wii: AnimParticleData, which effect goes on which bone.
struct AnimParticleData {
    int mBone;    // 0x0  AttachParticleEffect's first argument and an AttachmentNode's bone
    u32 mEffect;  // 0x4  the effect's resource id
    s16 mFlags;   // 0x8  with kSendEmitterPosToForeground or'd in for the selected Sim
    u16 field_0xa; // 0xa  the particle's ClientParams take it
};

// Wii: Effects::Effect, what a bone particle plays. One field of it.
class Effect {
public:
    u32 pad_0x0[0x12]; // 0x00
    int mForeground;   // 0x48  Wii: ClientParams::SetForegroundEffect
};

// Wii: EBoneParticle, an effect that follows a bone.
class EBoneParticle {
public:
    u32 pad_0x0[0x12];   // 0x00
    int mForeground;     // 0x48  set for the selected Sim
    u32 pad_0x4c;        // 0x4c
    cXPerson *mPerson;   // 0x50  names ours from here to mEmitter
    int mBone;           // 0x54  GetBonePosAndDirForParticle's
    u32 pad_0x58[2];     // 0x58
    u32 mEffect;         // 0x60  the emitter's resource id
    int mLoadState;      // 0x64  1 when the effect is to be made
    Effect *mPlaying;    // 0x68
    class REffectsEmitter *mEmitter; // 0x6c
    int mStopImmediate;  // 0x70  Wii: SetStopImmediate
    int mContinueOnSkillStart; // 0x74  not 0 keeps cleanupParticles from deleting it
    u32 pad_0x78[2];     // 0x78

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }
    EBoneParticle(cXPerson *person, const AnimParticleData *data, bool a); // 0x3079C8
    void operator delete(void *block) { MainHeap()->Free(block); }
    ~EBoneParticle();                                                      // 0x3453A0
    void Update();                                                         // 0x307AE0
    bool UpdateParticleLoad();                                             // 0x345250
    void RestartEffect();                                                  // 0x3452E0
    void Refresh();                                                        // 0x345340
    void SetContinueOnSkillStart(bool on) { mContinueOnSkillStart = on; }
    void SetStopImmediate(bool stop) { mStopImmediate = stop; }
    int GetShouldContinueOnSkillStart() const { return mContinueOnSkillStart; } // Wii's name
    void SetForeground(bool foreground)
    {
        if (mPlaying)
            mPlaying->mForeground = foreground;
        else
            mForeground = foreground;
    }
};

// Wii: RBIteratorPtrType, what callers hold a tree position with: the node itself.
typedef ERedBlackTreeNode RBIteratorPtrType;
// Wii: TRedBlackTree<K, V>, ERedBlackTree by type.
template <class K, class V>
class TRedBlackTree : public ERedBlackTree {
public:
    // Wii: a function, inlined on PS2 (cleanupParticles).
    void DeleteAll()
    {
        RBIteratorPtrType *node = Head();
        while (node) {
            RBIteratorPtrType *next = Next(node);
            delete GetValue(node);
            node = next;
        }
        RemoveAll();
    }
    static V GetValue(RBIteratorPtrType *node)
    {
        return (V)ERedBlackTree::GetValue(node);
    }
    bool Find(K key, V *value) const { return ERedBlackTree::Find(key, (u32 *)value) != 0; }
};
// Particles by effect id, then by bone.
typedef TRedBlackTree<u32, EBoneParticle *> ParticleTree;
typedef TRedBlackTree<u32, ParticleTree *> ParticleTrees;

// Wii: PropRef, a prop's models: a child Sim has its own.
class PropRef {
public:
    u32 mId;       // 0x0
    u32 mAdultId;  // 0x4  0 for the same one
    u32 pad_0x8;   // 0x8
    u8 field_0xc;  // 0xc  AddProp's second argument
};

// Wii: EPropItem, a model the Sim is holding.
class EPropItem {
public:
    u32 mId;         // 0x0
    int field_0x4;   // 0x4  drawn when DrawProps' second argument is set
    ERModel *mModel; // 0x8  0 until it has loaded
};

// Wii: RumbleDataElement.
class RumbleDataElement {
public:
    u16 field_0x0; // 0x0
    u16 field_0x2; // 0x2  out of 255
    f32 mTime;     // 0x4  seconds
};

// Wii: IKData, one limb's inverse kinematics: two bones that reach for a target. Three nodes,
// from the shoulder or hip to the hand or foot; its functions are in IKData.cpp. Field names
// without a Wii name are ours.
class IKData {
public:
    // Wii: IKData::eIKBoneIndices. Names ours.
    enum eIKBoneIndices { kRoot, kHinge, kEnd, kBoneCount };

    EMat4 mTarget;                    // 0x000  where the end is to go
    EMat4 mBones[kBoneCount];         // 0x040  how the clip has them (SetOriginalBonesPosOrient)
    EMat4 mBindPoses[kBoneCount];     // 0x100
    EMat4 mBindPosesInv[kBoneCount];  // 0x1c0
    int mBoneIndices[kBoneCount];     // 0x280  Init sets them
    f32 mUpperLength;                 // 0x28c  root to hinge
    f32 mLowerLength;                 // 0x290  hinge to end
    f32 mRestAngle;                   // 0x294  the hinge's bend in the bind pose
    f32 mTargetAngle;                 // 0x298  SetTargetAngle
    EVec3 mRestHinge;                 // 0x29c  the bind pose's hinge, seen from the root
    int mComputed;                    // 0x2a8  ComputeBoneInfo has run
    int field_0x2ac;                  // 0x2ac
    int IsArm() { return mIsArm; }
    int IsLeft() { return mIsLeft; }
    void SetIsArm(int arm) { mIsArm = arm; }
    void SetIsLeft(int left) { mIsLeft = left; }
    int mEnabled; // 0x2b0  what SetEnableIK sets; SAnimator2's IsIKEnabled reads it
    int field_0x2b4; // 0x2b4  cleared when it is switched off
    int mIsArm;      // 0x2b8  Wii: IsArm
    int mIsLeft;     // 0x2bc  Wii: IsLeft
    // vptr             0x2c0

    IKData(); // 0x11ABA8

    // The Wii's order; its vtable has no destructor either. PS2 vtable 0x4A88F8.
    virtual void ComputeIK(EAnimController *controller, EMat4 &mat);     // 0x11B4A0
    virtual void AdjustTargetHeight(EVec3 &target, f32 delta);           // 0x11D1B0
    virtual void SetTargetAngle(f32 angle);                              // 0x11D1C0
    virtual void ComputeIKBoneOrient(EAnimController *controller, EQuat &root, EQuat &hinge); // 0x11B090

    // Wii's names.
    void Init(u32 root, u32 hinge, u32 end);                             // 0x124888
    int GetIKBoneIdx(eIKBoneIndices bone) const;                         // 0x124898
    void SetEnableIK(bool enable); // 0x1248B8
    void SetOriginalBonesPosOrient(EAnimController *controller);         // 0x1248D0
    void ComputeBoneInfo(EAnimController *controller);                   // 0x11AC90
    void ComputeParentOrient(EAnimController *controller, EMat4 &orient, EMat4 &inverse); // inlined on PS2
    void PreRotateMatrixWithQuatNoTrans(EMat4 &mat, EQuat &rotation);    // 0x11AFA0
    void UpdateBoneInAnimController(EAnimController *controller, u32 node, EMat4 &orient,
        EMat4 &bindPoseInv); // inlined on PS2
    void UpdateChildBones(EAnimController *controller, u32 node, EMat4 &orient, EMat4 &endInv,
        EMat4 &bindPoseInv);                                             // 0x11B310
    static void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }
    static void operator delete(void *block) { MainHeap()->Free(block); }
};

// Wii: IKDataBoar and IKDataChimp, one limb of each.
class IKDataBoar : public IKData { // PS2 vtable 0x4A7A70
public:
    virtual void ComputeIK(EAnimController *controller, EMat4 &mat);     // 0x11BC10
    virtual void AdjustTargetHeight(EVec3 &target, f32 delta);           // 0x1237B8
    virtual void SetTargetAngle(f32 angle);                              // 0x1237C8
    virtual void ComputeIKBoneOrient(EAnimController *controller, EQuat &root, EQuat &hinge); // 0x11BF78
};

class IKDataChimp : public IKData { // PS2 vtable 0x4A7AB8
public:
    virtual void ComputeIK(EAnimController *controller, EMat4 &mat);     // 0x124950
    virtual void ComputeIKBoneOrient(EAnimController *controller, EQuat &root, EQuat &hinge); // 0x11C1E0
};

#endif
