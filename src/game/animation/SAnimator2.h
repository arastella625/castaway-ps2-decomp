#ifndef GAME_ANIMATION_SANIMATOR2_H
#define GAME_ANIMATION_SANIMATOR2_H

// The vtable stays an external symbol.
#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "common/eastl.h"

class AnimRef;
class StackElem;
class EResource;
class cXPerson;
class FTilePt;
class cXObject;
class ReconBuffer;
class PropRef;
class ERC;
class EShader;
class EACTrack;
class IKData;
class IdleAnimateParam;
class AwarenessManager;
class AnimateNewParam;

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

    virtual ~SAnimator();
    virtual void Initialize(cXPerson *person) = 0;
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
    virtual int FollowOneStep() = 0;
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
    u8 field_0x4;
    u8 mFlags;    // 0x05  bit 0 background, 1 backwards, 2 anim in parameter 0, 4 carry,
                  //       5 events to a local, 7 preload only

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
    int GetUsesStackVar() const { return (mFlags >> 2) & 1; }
    int GetMirrored() const { return mAnimType >> 7; }
};

// Wii: EAnimController, an ESim's animation tracks.
class EAnimController {
public:
    void SetAllTrackSpeed(f32 speed); // 0x403FA0
    void CalcNodeOrient(int node, EMat4 &mat); // 0x3F4668
    // Wii's names. flags is its eTrackFlags and type its eAnimatedObjectType.
    typedef void (*ProceduralFunc)(u32, EACTrack *, class ERCharacter *, EVec3 &, EVec3 &);
    typedef void (*NodeFunc)(u32, EACTrack *, const EMat4 &, class ERCharacter *,
        struct EACNodeState *);
    void Init(u32 character, int type, u32 a);                              // 0x3ED388
    void Update(EVec3 *a, EVec3 *b, EVec3 scale);                           // 0x3EDC78
    void SetTrackAnim(int flags, u32 anim, int a, f32 b, EACTrack **track); // 0x3F19B0
    void SetTrackAnim(int flags, const char *name);                         // 0x4038E8
    void SetProceduralTrack(int flags, ProceduralFunc func, NodeFunc nodeFunc,
        void *context);                                                     // 0x3F2C60
    void Enable(bool enable, const EMat4 &mat);                             // 0x404368
    u32 GetTrackAnimId(int flags);                                          // 0x3F1458
    void StopAllTracks();                                                   // 0x4037B0
};

// Wii: ESim, what draws a Sim. Only what the decompiled code reads.
class ESim {
public:
    u32 pad_0x0[0x5f];        // 0x000
    EResource *mNPCModel;     // 0x17c  Wii +0x16C; InitServiceNPC swaps it for the NPC's model
    u32 pad_0x180[0x87];      // 0x180
    EAnimController mAnimController; // 0x39c
    u32 pad_0x3a0[0xe1];      // 0x3a0
    cXPerson *mPerson;        // 0x724  Wii GetPerson
    u32 pad_0x728[0x10];      // 0x728
    int mPendingAnim;         // 0x768
    u32 pad_0x76c;            // 0x76c
    int mChangingSuit;        // 0x770  Wii +0x738, a byte: TryChangeSuit sets it while it waits
    u32 pad_0x774;            // 0x774
    int mDrawCurtain;         // 0x778  Wii +0x73a, a byte
    u32 pad_0x77c[8];         // 0x77c
    int mModelLoaded;         // 0x79c
    int mUpdateModel;         // 0x7a0  Wii: a byte at 0x744, set by UpdateSimModel

    int HasQueuedOperation() const;
    void DrawSim(bool draw);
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

    u32 pad_0x4[0x23];   // 0x004
    cXPerson *mPerson;   // 0x090  Wii +0x88
    ESim *mESim;         // 0x094  Wii +0x8c
    // The tiles of the path being walked (Wii +0x90: UpdatePortalMode calls its size).
    eastl::vector<FTilePt, eastl::allocator> *mRoute; // 0x098
    int mFollowMode;     // 0x09c  1 while the Sim follows a route (Wii +0x94)
    void *mCurDestNode;  // 0x0a0  the route node being walked to (Wii +0x98)
    u32 pad_0xa4;        // 0x0a4
    EVec3 mPos;          // 0x0a8  Wii +0xa0
    int mSnapToGrid;     // 0x0b4  Wii: a byte at 0xac
    u32 pad_0xb8;        // 0x0b8
    u32 mPendingLowMotiveAnim; // 0x0bc  an animation id held by _animman while bit 20 of mAnimFlags is set
    u32 pad_0xc0;        // 0x0c0
    int mAnimState;      // 0x0c4
    f32 mRealDir;        // 0x0c8  Wii +0xc0
    u32 pad_0xcc[0x1d];  // 0x0cc
    // Speeds measured from the walk and run clips by setMovementVelocityFromAnimation
    // (0x1060B8), in sixteenths of a tile per second: walk, run, the two alternates of those,
    // one unknown, then styles 3 and 4. docs/formats/locomotion.md.
    f32 mClipVelocity[7]; // 0x140
    int mDesiredAnimState; // 0x15c
    u32 pad_0x160[0x12]; // 0x160
    f32 mPlayRate;       // 0x1a8  the rate the tracks should play at
    f32 mAppliedPlayRate; // 0x1ac  the rate last given to the tracks
    u32 pad_0x1b0;       // 0x1b0
    int field_0x1b4;     // 0x1b4  IsSmoothRouteEnabled turns smooth routes off when it is 2 (Wii +0x1ac)
    u32 pad_0x1b8[9];    // 0x1b8
    int mOutfit;         // 0x1dc  the outfit worn; TryChangeSuit waits for person data 2 to match
    u32 pad_0x1e0[0x16]; // 0x1e0
    int mAnimating;      // 0x238
    u32 pad_0x23c[0x109]; // 0x23c
    int mCheckDrawCurtain; // 0x660  Wii: a byte at 0x655
    // UpdatePortalMode: 1 once the next-to-last path tile is outside the current room,
    // 2 after that tile is back inside (the Sim went through the door), 0 otherwise.
    s8 mPortalState;     // 0x664  Wii +0x656
    u8 pad_0x665[3];     // 0x665
    u32 pad_0x668;       // 0x668
    int mPortalModeDone; // 0x66c  Wii byte +0x65b; set once UpdatePortalMode has run
    u32 pad_0x670[0xf];  // 0x670
    u32 mAnimFlags;      // 0x6ac  bit 31 turns smooth routes off
    u32 pad_0x6b0;       // 0x6b0
    AwarenessManager *mAwareness; // 0x6b4  Wii +0x6a0
    u32 pad_0x6b8[9];    // 0x6b8
    f32 field_0x6dc;     // 0x6dc  ComputeOffset returns the smaller of these two (Wii +0x6c8, +0x6d0)
    u32 pad_0x6e0;       // 0x6e0
    f32 field_0x6e4;     // 0x6e4
    u32 pad_0x6e8[0x33]; // 0x6e8
    int field_0x7b4;     // 0x7b4  IsSmoothRouteEnabled turns smooth routes off when it is 1 (Wii +0x7a0)

    // SAnimator's slots, in order.
    virtual ~SAnimator2();
    virtual void Initialize(cXPerson *person);
    virtual void Render(int pass);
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
    virtual int FollowOneStep();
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
    virtual void *GetCurDestNode();
    virtual void StartDefaultIdle();
    virtual void AddProp(u32 id, bool a);
    virtual void RemoveProp(u32 index);
    virtual cXObject *GetAwareOfObject();
    virtual f32 GetZRotation();
    virtual f32 GetXRotation();
    virtual void rotateAnimation(f32 x, f32 y, f32 z);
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
    virtual void selectRandomIdle();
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

    int PendingAnimationLoaded(long &result, const AnimateNewParam *param);
    void EnableSmoothRoute();
    void DisableSmoothRoute();
    long resolveSkillForPrimitive(StackElem *elem, const AnimateNewParam *param, const AnimRef *&ref, bool &second);
    void PreloadEvents(const AnimRef *ref);
    long PreloadOnly(bool &preloaded, const AnimateNewParam *param, const AnimRef *&ref, StackElem *elem);
    void UpdateAnimationValidity();
    long BackgroundBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref);
    long FXAnimationBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
    long TurnOffAnim();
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
    static bool s_bwallArrayDirty; // 0x491E94
    static void SetWallArrayDirty() { s_bwallArrayDirty = true; } // Wii's name, inlined on PS2
    void SetPlayerControl(bool control); // 0x120BD0
};

#endif
