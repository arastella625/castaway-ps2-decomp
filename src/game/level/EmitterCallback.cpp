#include "game/level/Emitter.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EOrderTableData.h"

extern f32 _gamedt; // 0x49FDC8  Wii's name
extern "C" void PEmitterSubmitParticles(EmitterSource *source, f32 dt); // 0x3FFA90

void Emitter::PEmitterSubmitParticlesCB(ELevelDrawData &data, EOrderTableData *entry)
{
    Emitter *emitter = (Emitter *)entry->mOwner;
    if (emitter->mSource) {
        PEmitterSubmitParticles(emitter->mSource, _gamedt);
        data.DirtyModelMatrix();
        data.DirtyShader();
        data.DirtyLights();
    }
}
