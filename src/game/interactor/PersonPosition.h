#ifndef GAME_INTERACTOR_PERSONPOSITION_H
#define GAME_INTERACTOR_PERSONPOSITION_H

#include "game/animation/SAnimator2.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core2/cXPerson.h"

namespace InteractorModule {

// GetPersonPosition's body, which RayInteractor::Update inlines. It calls CTilePt's out-of-line
// copies there, so that file defines CTILEPT_DECLARE_ONLY.
// Where a Sim stands, from its animation: bone 2, raised to bone 3 with `highest`, or on the
// ground. While the animation has no position yet it is the Sim's tile.
inline void GetPersonPositionInline(EVec3 *pos, const cXPerson *person, bool ground, bool highest)
{
    if (!person)
        return;
    SAnimator2 *animator = (SAnimator2 *)person->mAnimator;
    if (animator) {
        animator->GetBonePos((SAnimator::BoneIdx)2, *pos);
        if (ground) {
            pos->z = 0.0f;
        } else {
            EVec3 other;
            animator->GetBonePos((SAnimator::BoneIdx)3, other);
            if (highest && pos->z < other.z)
                pos->z = other.z;
        }
    }
    if (!animator || pos->x * pos->x + pos->y * pos->y + pos->z * pos->z < 0.5f) {
        *pos = person->GetCTilePt().GetEVec3M();
        if (ground) {
            pos->z = 0.0f;
        } else {
            EVec3 other;
            animator->GetBonePos((SAnimator::BoneIdx)2, other);
            pos->z = other.z;
        }
    }
}

}

#endif
