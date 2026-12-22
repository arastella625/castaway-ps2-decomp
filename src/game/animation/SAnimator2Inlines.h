#ifndef GAME_ANIMATION_SANIMATOR2INLINES_H
#define GAME_ANIMATION_SANIMATOR2INLINES_H

// SAnimator2's helpers that PS2 inlines in more than one of its files.

#include "engine/resource/ERAnim.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/TweakTools.h"

// Wii: DetachMonitoredTrack, which PS2 also has as a function.
inline void SAnimator2::DetachMonitoredTrackInline()
{
    mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, 0.0f, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
    mMonitoredTrack = 0;
}

// Wii: SetIdleAnimPlaybackParameters. Every idle but one loops.
inline void SAnimator2::SetIdleAnimPlaybackParameters(EACTrack *track)
{
    if (track) {
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate);
        if (track->mAnim->GetResId() != 0xbe5c96f1)
            track->field_0x11 = 0;
    }
}

#endif
