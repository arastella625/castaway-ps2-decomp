#include "game/animation/AnimProps.h"
#include "engine/effects/EffectsManager.h"
#include "engine/manager/EffectsEmitterManager.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"

extern EffectsEmitterManager g_effectsEmitterMan; // 0x582DB8

// The particle's first fields are the ClientParams its effect starts from.
inline Effect *CreateBoneEffect(EBoneParticle *particle)
{
    return (Effect *)Effects::EffectsManager::GetSingleton()->CreateEffect(
        *particle->mEmitter, (Effects::Effect::ClientParams *)particle);
}

// Whether the effect is running, once its emitter has loaded.
bool EBoneParticle::UpdateParticleLoad()
{
    if (mLoadState == 1) {
        if (mEmitter)
            return true;
        mEmitter = (REffectsEmitter *)g_effectsEmitterMan.GetRef(mEffect);
        if (!mEmitter)
            return false;
        mPlaying = CreateBoneEffect(this);
        if (!mPlaying)
            return false;
        return true;
    }
    return false;
}

void EBoneParticle::RestartEffect()
{
    if (mPlaying) {
        if (mPerson)
            ((SAnimator *)mPerson->mAnimator)->GetBonePosAndDirForParticle(mBone, *(EMat4 *)this);
        Refresh();
    }
}

void EBoneParticle::Refresh()
{
    Effect *old = mPlaying;
    if (old) {
        mPlaying = CreateBoneEffect(this);
        Effects::EffectsManager::GetSingleton()->DeleteEffect(*(Effects::Effect *)old);
    }
}
