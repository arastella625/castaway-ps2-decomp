#include "engine/effects/EffectsManager.h"

// Wii: Effects::Effect's own methods (engine/effects). On PS2 they follow the effects math.

namespace Effects {

Effect::Effect()
{
    DefaultInit();
}

Effect::Effect(const ClientParams &params)
{
    mParams = params;
    DefaultInit();
}

Effect::~Effect()
{
}

// Wii: the effect starts at its own transform, with flags 0xD04.
void Effect::DefaultInit()
{
    mFlags = 0xD04;
    mWorld = mParams.mTransform;
}

// Wii: takes the parent's transform; unless bit 2 of the flags is set, only its position
// counts and the rotation goes back to the identity.
void Effect::SetParentTransform(const EMat4 &transform)
{
    mWorld = transform;
    if (!(mFlags & 4)) {
        mWorld.m[0][0] = 1.0f;
        mWorld.m[0][1] = 0.0f;
        mWorld.m[0][2] = 0.0f;
        mWorld.m[1][0] = 0.0f;
        mWorld.m[1][1] = 1.0f;
        mWorld.m[1][2] = 0.0f;
        mWorld.m[2][0] = 0.0f;
        mWorld.m[2][1] = 0.0f;
        mWorld.m[2][2] = 1.0f;
    }
}

} // namespace Effects
