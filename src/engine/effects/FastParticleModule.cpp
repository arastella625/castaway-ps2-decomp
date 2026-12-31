#include "engine/effects/EffectsManager.h"

namespace Effects {

void FastParticleEmitter::InitModule()
{
    InitParticlePool();
    InitVifBuffers();
}

} // namespace Effects
