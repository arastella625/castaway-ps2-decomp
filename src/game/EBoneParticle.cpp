#include "game/animation/AnimProps.h"
#include "engine/effects/EffectsManager.h"
#include "engine/manager/EffectsEmitterManager.h"
#include "engine/resource/REffectsAttachment.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"

extern EffectsEmitterManager g_effectsEmitterMan; // 0x582DB8

// The particle's first fields are the ClientParams its effect starts from.
inline Effect *CreateBoneEffect(EBoneParticle *particle)
{
    return (Effect *)Effects::EffectsManager::GetSingleton()->CreateEffect(
        *particle->mEmitter, (Effects::Effect::ClientParams *)particle);
}

// Wii: AnimParticleData::GetFlag and GetEffectType, inlined on PS2.
inline bool GetFlag(const AnimParticleData *data, u8 flag) { return (data->mFlags & flag) != 0; }
inline int GetEffectType(const AnimParticleData *data)
{
    return data->mFlags & ~(AttachmentNode::kUseEmitterPosForAlphaSort | AttachmentNode::kSendEmitterPosToForeground);
}

EBoneParticle::EBoneParticle(cXPerson *person, const AnimParticleData *data, bool a)
{
    Effects::Effect::ClientParams *params = new ((void *)this) Effects::Effect::ClientParams;
    mBone = data->mBone;
    mPerson = person;
    mPlaying = 0;
    mEmitter = 0;
    mEffect = data->mEffect;
    mLoadState = GetEffectType(data);
    params->field_0x40 = data->field_0xa;
    params->field_0x4c = GetFlag(data, AttachmentNode::kUseEmitterPosForAlphaSort);
    params->field_0x48 = GetFlag(data, AttachmentNode::kSendEmitterPosToForeground);
    mContinueOnSkillStart = a;
    mStopImmediate = 0;
    if (mLoadState == 1) {
        if (mPerson)
            ((SAnimator *)mPerson->mAnimator)->GetBonePosAndDirForParticle(mBone, *(EMat4 *)this);
        g_effectsEmitterMan.AddRefAsync(mEffect);
    }
    UpdateParticleLoad();
}

// An effect that may run out does, with the two flags; one that must stop at once is deleted.
EBoneParticle::~EBoneParticle()
{
    mPerson = 0;
    if (mPlaying) {
        if (!mStopImmediate) {
            ((Effects::Effect *)mPlaying)->mFlags |= 0x1400;
            ((Effects::Effect *)mPlaying)->Stop();
        } else {
            Effects::EffectsManager::GetSingleton()->DeleteEffect(*(Effects::Effect *)mPlaying);
        }
        mPlaying = 0;
        mEmitter = 0;
    }
    if (mEffect && mLoadState == 1) {
        g_effectsEmitterMan.DelRefAsync(mEffect, 1);
        mEmitter = 0;
        mEffect = 0;
    }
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
