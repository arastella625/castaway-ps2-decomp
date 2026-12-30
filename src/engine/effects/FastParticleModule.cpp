#include "engine/effects/EffectsManager.h"

namespace Effects {

void FastParticleEmitter::InitModule()
{
    InitParticlePool();
    InitUnusedNumbers();
}

} // namespace Effects
