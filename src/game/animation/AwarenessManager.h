#ifndef GAME_ANIMATION_AWARENESSMANAGER_H
#define GAME_ANIMATION_AWARENESSMANAGER_H

#pragma interface

#include "common/types.h"
#include "base/core/EQuat.h"
#include "common/EVec3.h"

class AnimRef;
class EAnimController;
class EACTrack;
class ERCharacter;
struct EACNodeState;
class ESim;
class SAnimator2;
class cXObject;
class cXPerson;

// Wii: AwarenessManager, what a Sim's animator uses to turn its head toward an object. PS2
// vtable 0x4A8AC8, last in the object; the Wii's comes first, so its offsets are 4 more.
class AwarenessManager {
public:
    void handleAwarenessAnimations(u32 state); // 0x121D38
    static void SetIsRaining(bool raining);    // 0x121D88  Wii's name

    // Bit 0 the player controls the Sim, 3 set when the object is cleared, 5 while there is
    // one, 9 an auto-carry runs, 11 the object was killed, 12 a carry clip is loading.
    u32 mFlags;           // 0x00
    SAnimator2 *mAnimator; // 0x04
    EAnimController *mController; // 0x08
    EVec3 mAngle;         // 0x0c  the head's turn so far (GetFirstNodeRotation). Name ours
    f32 mLookupDelay;     // 0x18  random, up to kAwarenessLookupDelay seconds. Name ours
    int field_0x1c;       // 0x1c  -1 at rest
    int field_0x20;       // 0x20  set to 1 with a new object
    cXObject *mObject;    // 0x24  the object the Sim is aware of
    EVec3 mTarget;        // 0x28  cleared with the object
    int mBones[2];        // 0x34  the animator's third and fifth bone (Wii: GetBoneIndex)
    f32 mTimeMultiplier;  // 0x3c  Wii: SetTimeMultiplier
    f32 mPauseMultiplier; // 0x40  the animator's other multiplier, +0x1B0. Name ours
    cXPerson *mPerson;    // 0x44
    ESim *mESim;          // 0x48
    u32 mPendingCarryAnim; // 0x4c  ClearPendingCarryAnim drops it
    int field_0x50;       // 0x50
    int field_0x54;       // 0x54  -1 at rest
    f32 field_0x58;       // 0x58
    const AnimRef *mInfluenceAnim; // 0x5c  the passive influence clip. Name ours
    // vptr                  0x60

    AwarenessManager(); // 0x121898
    // Its body, which PS2 inlines in the boar's and the chimp's Initialize.
    inline void Construct()
    {
        mAngle = EVec3(0.0f);
        mLookupDelay = 0.0f;
        field_0x1c = -1;
        field_0x20 = 0;
        mObject = 0;
        mTarget = EVec3(0.0f);
        mInfluenceAnim = 0;
        field_0x58 = 0.0f;
        mBones[0] = 0;
        mBones[1] = 0;
        mTimeMultiplier = 0.0f;
        mPauseMultiplier = 0.0f;
        mPerson = 0;
        mESim = 0;
        mPendingCarryAnim = 0;
        field_0x50 = 0;
        field_0x54 = -1;
        mFlags = 0;
    }
    // The order is the vtable's, the same as the Wii's.
    virtual void Init(SAnimator2 *animator, EAnimController *controller); // 0x121940
    virtual ~AwarenessManager();                                          // 0x121B88
    virtual EQuat GetFirstNodeRotation(f32 time, const EVec3 &limit);      // 0x110A08
    virtual EQuat GetSecondNodeRotation(const EVec3 &limit) const;         // 0x110B68
    virtual void handleAwarenessTurningAnimation();                       // 0x121E88
    virtual int SetAwarenessTargetAngle(cXObject *object);               // 0x1111D8
    virtual void RelationshipAwarenessCheck(u32 time);                    // 0x122198
    virtual void RainAwarenessCheck();                                    // 0x1221B8
    virtual void PassiveInfluenceAwarenessCheck(u32 time);                // 0x1127D8
    virtual int StartPassiveInfluenceAnimation(const AnimRef *ref);       // 0x112670
    virtual int CanSeePlayer();                                           // 0x122030
    virtual void startAutoCarry();                                        // 0x112C80

    void Reset();                        // 0x121A48
    void ClearPendingCarryAnim();        // 0x121B30
    inline void ClearPendingCarryAnimInline();
    void AwarenessCheck(u32 time);       // 0x121C38
    // Wii's names.
    void MemoryAwarenessClearAction();    // 0x111BC0
    void StopPassiveInfluenceAnimation(); // 0x112538
    void endAutoCarry();                  // 0x122548
    void UpdateAwarenessAngle(u32 time);  // 0x1120E0
    bool AwarenessAutoRunCheck(f32 distance) const; // 0x121DA0, Wii's name
    void SetPlayerControl(bool control); // 0x121DF8
    bool IsMemoryAwarenessAnimDone(); // 0x122140
    void SetTimeMultiplier(f32 multiplier) { mTimeMultiplier = multiplier; }
    int SetAwareOfObject(cXObject *object);       // 0x121F48
    int SetAwareOfObjectKilled(cXObject *object); // 0x121F90
    int ClearAwareOfObject(cXObject *object);     // 0x121FC0
    cXObject *GetAwareOfObject() { return mObject; } // Wii: a function, inlined on PS2
    static f32 kAwarenessSmallEpsilon; // 0x491ED8
    // Wii's names.
    void MemoryAwarenessCheck(u32 state);              // 0x112260
    bool shouldAutoCarry();                            // 0x122448
    f32 GetDeltaAngleToTargetObject(cXObject *object); // 0x112A90
    void handleMemoryAwarenessAnimation(u32 state);    // 0x121E30
    void handlePassiveInfluenceAnimation(u32 state);   // 0x1113C0
    void StartMemoryAwarenessAnimation(int action, int index); // 0x111720  the Wii's first is an eAwarenessAction
    static void AwarenessAnimateHeadLeadsMotion(u32 frame, EACTrack *track, const EMat4 &mat,
        ERCharacter *character, EACNodeState *nodes);  // 0x110C38
    static void AwarenessAnimateTorsoLeadsMotion(u32 frame, EACTrack *track, const EMat4 &mat,
        ERCharacter *character, EACNodeState *nodes);  // 0x110F20
    // Wii's names.
    bool IsTimeToCheckMemoryAwareness(u32 state);       // 0x1114A8
    void StartMemoryAwarenessSprite();                 // 0x1115B8
    void SetMemoryAwarenessActionToTry(cXObject *object); // 0x111900
    void ClearPendingMemoryAwarenessAnim();            // 0x1220E0
    cXObject *GetPlayerObject(int index) const;        // 0x122280
    void getPassiveInfluenceSkillID(s8 kind, const AnimRef *&ref);      // 0x122290
    void getAwarenessSkillID(int action, int index, const AnimRef *&ref); // 0x122308
    // Wii: functions, inlined on PS2.
    inline int SetPendingMemoryAwarenessAnim(int action, int index);
    inline void GetActiveMemoryCategory(cXObject *object, int &memory, int &category);
    inline bool ShouldAwarenessBeActive(u32 state);
    inline bool IsMemoryAwarenessAnimDoneInline();
    int GetAwarenessAction() const { return field_0x20; }
    bool IsAutoCarryActive() const { return ((int)mFlags >> 9) & 1; } // Wii's name
    bool IsMemoryAwarenessAnimPending() const { return ((int)mFlags >> 4) & 1; }
    // Up to kAwarenessLookupDelay seconds, at random.
    void SetRandomLookupDelay();
};

#endif
