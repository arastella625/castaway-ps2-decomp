#include "game/animation/SAnimator2.h"

#include "game/simulator/core2/StackElem.h"

// Primitive 0x2c on a Sim. It returns 2 and waits while an animation plays. An animation event
// is a return of 0, and the end of the animation a return of 1.
long SAnimator2::TryAnimate(StackElem *elem, const AnimateNewParam *param)
{
    long result = -1;
    int event = 0;
    const AnimRef *ref = 0;
    bool second = false;
    int behavior = param->GetBehavior();

    if (!mESim->mModelLoaded)
        return 2;
    if (!PendingAnimationLoaded(result, param))
        return result;
    bool preloaded;
    result = PreloadOnly(preloaded, param, ref, elem);
    if (preloaded)
        return result;
    s16 anim = param->mAnim;
    if (mESim->HasQueuedOperation() || mESim->mPendingAnim != -1) {
        result = 2;
        UpdateAnimationValidity();
        return result;
    }
    mAnimFlags &= ~0x2000;
    if (param->GetUsesStackVar())
        anim = elem->GetParams()[0];
    mESim->DrawSim(true);
    switch (behavior) {
    case 1:
        return BackgroundBehavior(param, anim, ref);
    case 4:
        return FXAnimationBehavior(param, anim, ref, elem);
    case 2:
    case 5:
        return CarryBehavior(param, anim, ref, elem);
    case 3:
        second = true;
        break;
    }
    if (anim == 0)
        return TurnOffAnim();
    mAnimating = 1;
    if (ProcessAnimatePrimitiveNotEntered(result, param, ref, elem, second, param->GetMirrored()))
        return result;
    if (DequeueAnimEvent(&event))
        return ProcessDequeueEvent(param, event, elem);
    return ProcessNoDequeueEvent(param, event, elem);
}

// Wii: EResourceManager and its instance _animman.
class EResourceManager {
public:
    int PreloadResource(u32 id);
};
extern EResourceManager _animman;

// Bit 7 of Animate's flags: ask for the animation to load and go no further.
long SAnimator2::PreloadOnly(bool &preloaded, const AnimateNewParam *param, const AnimRef *&ref, StackElem *elem)
{
    preloaded = false;
    long result = -1;
    if (param->mFlags >> 7) {
        bool second;
        if (resolveSkillForPrimitive(elem, param, ref, second) == -1) {
            preloaded = true;
            return 1;
        }
        PreloadEvents(ref);
        result = 0;
        int loaded = _animman.PreloadResource(*(const u32 *)ref);
        preloaded = true;
        if (loaded)
            result = 1;
    }
    return result;
}

// Wii: the costume's model name for an outfit. Outfit 2 is a swimsuit, one of three at random;
// outfit 3 has no costume on PS2 (the Wii's table has an eleventh entry).
const char *SAnimator2::GetCostumeName(SAnimator::OutfitS2C outfit)
{
    switch (outfit) {
    case 1:
        return "naked";
    case 2:
        switch (rand() % 3) {
        case 0:
            return "swimsuit";
        case 1:
            return "swimsuit2";
        case 2:
            return "swimsuit3";
        }
        return 0;
    case 4:
        return "marriage";
    case 5:
        return "PJ";
    case 6:
        return "workout";
    case 7:
        return "sci_fi_jumpsuit";
    case 8:
        return "yeti";
    case 9:
        return "panda";
    case 10:
        return "robot";
    }
    return 0;
}
