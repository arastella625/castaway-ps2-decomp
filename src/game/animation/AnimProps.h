#ifndef GAME_ANIMATION_ANIMPROPS_H
#define GAME_ANIMATION_ANIMPROPS_H

#include "common/types.h"
#include "common/EString.h"
#include "common/eastl.h"
#include "base/core/engine/dependencies/EAHeap.h"

class cXPerson;
class ERModel;
class EBoneParticle;
class Effect;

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
};

// Wii: AttachmentNode, one entry of an REffectsAttachment.
class AttachmentNode {
public:
    s8 mFlags;   // 0x0
    s8 mBoneId;  // 0x1  negative for none
    u16 pad_0x2; // 0x2
    u32 mEffect; // 0x4

    static const u8 kSendEmitterPosToForeground; // 0x504C54
    s8 GetBoneId() const { return mBoneId; }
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
    u32 pad_0x4c[7];     // 0x4c
    Effect *mPlaying;    // 0x68
    u32 pad_0x6c;        // 0x6c
    int mStopImmediate;  // 0x70  Wii: SetStopImmediate
    int field_0x74;      // 0x74  0 keeps cleanupParticles from deleting it
    u32 pad_0x78[2];     // 0x78

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }
    EBoneParticle(cXPerson *person, const AnimParticleData *data, bool a); // 0x3079C8
    ~EBoneParticle();                                                      // 0x3453A0
    void Update();                                                         // 0x307AE0
    void SetStopImmediate(bool stop) { mStopImmediate = stop; }
    void SetForeground(bool foreground)
    {
        if (mPlaying)
            mPlaying->mForeground = foreground;
        else
            mForeground = foreground;
    }
};

// Wii: RBIteratorPtrType and ERedBlackTree (base/core), a tree from a u32 to a u32 whose nodes
// are also a list in key order.
class RBIteratorPtrType {
public:
    u32 pad_0x0[4];           // 0x00
    RBIteratorPtrType *mNext; // 0x10
    u32 pad_0x14[2];          // 0x14
    u32 mValue;               // 0x1c
};
class ERedBlackTree {
public:
    RBIteratorPtrType *mHead; // 0x0
    u32 pad_0x4[2];           // 0x4

    RBIteratorPtrType *Head() const { return mHead; }
    static RBIteratorPtrType *Next(RBIteratorPtrType *node) { return node->mNext; }
    static u32 GetValue(RBIteratorPtrType *node) { return node->mValue; }
    bool Find(u32 key, u32 *value) const; // 0x3DD860
};
template <class K, class V>
class TRedBlackTree : public ERedBlackTree {
public:
    static V GetValue(RBIteratorPtrType *node)
    {
        return (V)ERedBlackTree::GetValue(node);
    }
    bool Find(K key, V *value) const { return ERedBlackTree::Find(key, (u32 *)value); }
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

// Wii: EAnimNote, an event in a clip.
class EAnimNote {
public:
    u32 field_0x0; // 0x0
    int mType;     // 0x4
    EString mText; // 0x8
};

// Wii: IKData, one limb's inverse kinematics. Only the switch.
class IKData {
public:
    u8 pad_0x0[0x2b0];
    int mEnabled; // 0x2b0  what SetEnableIK sets; SAnimator2's IsIKEnabled reads it

    void SetEnableIK(bool enable); // 0x1248B8
};

#endif
