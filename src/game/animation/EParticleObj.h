#ifndef GAME_ANIMATION_EPARTICLEOBJ_H
#define GAME_ANIMATION_EPARTICLEOBJ_H

#include "common/EVec3.h"
#include "common/EVec3.h"
#include "common/types.h"
#include "base/core/ENodeList.h"

class EAnimController;
class REffectsAttachment;

// Wii: Effects::EParticleObj, the particle effects one attachment resource plays. Only what
// decompiled code reads; new allocates 0x14 bytes.
namespace Effects {
class EParticleObj {
public:
    ENodeList mEffects;                  // 0x00  Wii: TNodeList<Effects::EParticleEffect *>
    const REffectsAttachment *mAttachment; // 0x0c  what it was made from. Name ours
    int field_0x10;                      // 0x10  a byte on Wii

    EParticleObj();                                                           // 0x123768
    ~EParticleObj();                                                          // 0x115A88
    bool CreateEffects(const EMat4 &mat, f32 a, u32 id);                      // 0x115BC8
    bool CreateEffects(const EMat4 &mat, f32 a, const struct ObjAnimDef *def); // 0x123788
    void UpdateEffectPosAndAlphaFade(EAnimController &anim, f32 a, const EMat4 &mat, EVec3 *pos,
                                     f32 fade);                               // 0x115E60
};
}

#endif
