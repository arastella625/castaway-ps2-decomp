#ifndef GAME_ANIMATION_LOWMOTIVEANIM_H
#define GAME_ANIMATION_LOWMOTIVEANIM_H

#include "game/animation/EAnimManager.h"
#include "game/animation/SAnimator2.h"

// Loading and dropping a low-motive clip, which SAnimator2's source files each inline.

inline void SAnimator2::ClearLowMotivePendingAnimInline()
{
    if ((mAnimFlags & 0x100000) && mPendingLowMotiveAnim) {
        _animman.DelRefAsync(mPendingLowMotiveAnim, 1);
        mPendingLowMotiveAnim = 0;
        mAnimFlags &= ~0x100000;
    }
}

inline void SAnimator2::SetPendingLowMotiveAnimInline(const AnimRef *&ref)
{
    if (mAnimFlags & 0x100000) {
        if (mPendingLowMotiveAnim && mPendingLowMotiveAnim != ref->mId) {
            ClearLowMotivePendingAnimInline();
            SetPendingLowMotiveAnim(ref);
        }
    } else {
        _animman.AddRefAsync(ref->mId);
        mPendingLowMotiveAnim = ref->mId;
        mAnimFlags |= 0x100000;
    }
}

#endif
