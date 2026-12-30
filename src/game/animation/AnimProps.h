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

// Wii: IKData, one limb's inverse kinematics. Only the switches.
class IKData {
public:
    u8 pad_0x0[0x2b0];
    int IsArm() { return mIsArm; }
    int IsLeft() { return mIsLeft; }
    int mEnabled; // 0x2b0  what SetEnableIK sets; SAnimator2's IsIKEnabled reads it
    int field_0x2b4; // 0x2b4  cleared when it is switched off
    int mIsArm;      // 0x2b8  Wii: IsArm
    int mIsLeft;     // 0x2bc  Wii: IsLeft
    // vptr             0x2c0

    // The Wii's order; its vtable has no destructor either.
    virtual void ComputeIK(EAnimController *controller, EMat4 &mat);
    virtual void AdjustTargetHeight(EVec3 &target, f32 delta);

    void SetEnableIK(bool enable); // 0x1248B8
    static void operator delete(void *block) { MainHeap()->Free(block); }
};

#endif
