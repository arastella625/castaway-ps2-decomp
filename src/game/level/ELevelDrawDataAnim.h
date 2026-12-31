#ifndef GAME_LEVEL_ELEVELDRAWDATAANIM_H
#define GAME_LEVEL_ELEVELDRAWDATAANIM_H

#include "game/animation/SAnimator2.h"
#include "game/level/ELevelDrawData.h"

// Out of ELevelDrawData.h because it needs EAnimController's members.
inline void ELevelDrawData::AnimController(EAnimController *anim, int list)
{
    if (mAnimController != anim) {
        mModelMatrix = 0;
        mAnimController = anim;
        const EMat4 *matrices = anim->GetNodeMatrices();
        int count = anim->GetNodeCount();
        if (list)
            mRC->ModelMatrixList(matrices, count);
        else
            mRC->ModelMatrices(matrices, count);
    }
}

#endif
