#ifndef GAME_ANIMATION_SANIMATOR2_H
#define GAME_ANIMATION_SANIMATOR2_H

// The vtable stays an external symbol.
#pragma interface

#include "common/types.h"

class AnimRef;
class StackElem;
class EResource;
class cXPerson;

extern "C" int rand(); // 0x47DC18

// Wii: SAnimator, whose outfit enum GetCostumeName takes. 1 naked, 2 swimsuit, 4 marriage,
// 5 PJ, 6 workout, 7 sci-fi jumpsuit, 8 yeti, 9 panda, 10 robot (from the names returned).
namespace SAnimator {
enum OutfitS2C {
};
}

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

// Wii: ESim, what draws a Sim. Only what TryAnimate and InitServiceNPC read.
class ESim {
public:
    u32 pad_0x0[0x5f];        // 0x000
    EResource *mNPCModel;     // 0x17c  Wii +0x16C; InitServiceNPC swaps it for the NPC's model
    u32 pad_0x180[0x169];     // 0x180
    cXPerson *mPerson;        // 0x724  Wii GetPerson
    u32 pad_0x728[0x10];      // 0x728
    int mPendingAnim;         // 0x768
    u32 pad_0x76c[0xc];       // 0x76c
    int mModelLoaded;         // 0x79c
    int mUpdateModel;         // 0x7a0  Wii: a byte at 0x744, set by UpdateSimModel

    int HasQueuedOperation() const;
    void DrawSim(bool draw);
    void UpdateSimModel() { mUpdateModel = 1; } // Wii: a function, inlined on PS2
    void InitServiceNPC(const Sim::NPC *npc);
};

// Wii: SAnimator2's virtual functions in vtable order, as far as TryAnimate reaches. The vptr is
// at offset 0, which needs a base holding only that.
class SAnimatorVirtuals {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param);
    virtual void Slot9();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    virtual void Slot13();
    virtual void Slot14();
    virtual void Slot15();
    virtual void Slot16();
    virtual int DequeueAnimEvent(int *event);
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    virtual void Slot31();
    virtual void Slot32();
    virtual void Slot33();
    virtual void Slot34();
    virtual void Slot35();
    virtual void Slot36();
    virtual void Slot37();
    virtual void Slot38();
    virtual void Slot39();
    virtual void Slot40();
    virtual void Slot41();
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void Slot49();
    virtual void Slot50();
    virtual void Slot51();
    virtual void Slot52();
    virtual void Slot53();
    virtual void Slot54();
    virtual void Slot55();
    virtual void Slot56();
    virtual void Slot57();
    virtual void Slot58();
    virtual void Slot59();
    virtual void Slot60();
    virtual void Slot61();
    virtual long CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
};

// Runs a Sim's animations. The field offsets are PS2's.
class SAnimator2 : public SAnimatorVirtuals {
public:
    // Wii: SAnimator2::eWalkRunStyle. 0 walk, 1 and 2 run, 3 and 4 use the clip's speed, 6 a
    // sidestep, 8 and 9 free move. The names of the values aren't known.
    enum eWalkRunStyle {
    };

    u32 pad_0x4[0x24];   // 0x004
    ESim *mESim;         // 0x094
    u32 pad_0x98;        // 0x098
    int field_0x9c;      // 0x09c  1 while the Sim follows a route
    u32 pad_0xa0[9];     // 0x0a0
    int mAnimState;      // 0x0c4
    u32 pad_0xc8[0x1e];  // 0x0c8
    // Speeds measured from the walk and run clips by setMovementVelocityFromAnimation
    // (0x1060B8), in sixteenths of a tile per second: walk, run, the two alternates of those,
    // one unknown, then styles 3 and 4. docs/formats/locomotion.md.
    f32 mClipVelocity[7]; // 0x140
    int mDesiredAnimState; // 0x15c
    u32 pad_0x160[0x36]; // 0x160
    int mAnimating;      // 0x238
    u32 pad_0x23c[0x11c]; // 0x23c
    u32 mAnimFlags;      // 0x6ac

    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param);
    f32 GetTrackScaleVelocityFactor(); // vtable slot 52 on PS2

    // Wii keeps these as functions; PS2 inlines them in DirectInteractor's.
    bool IsRouting() { return field_0x9c == 1; }
    int GetAnimState() { return mAnimState; }
    void SetDesiredAnimState(int state) { mDesiredAnimState = state; }

    int PendingAnimationLoaded(long &result, const AnimateNewParam *param);
    void EnableSmoothRoute();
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
    static void DeallocateStaticAnimationElements(); // 0x10E268
};

#endif
