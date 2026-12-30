#include "engine/graphics/PSystem.h"
#include "game/level/Emitter.h"

// EInstance's destructor, which the game also has out of line.
inline EInstance::~EInstance()
{
    RemoveFromLevel();
}

Emitter::~Emitter()
{
    PEmitter *emitter = (PEmitter *)mSource;
    if (emitter && !(emitter->mFlags & 0x4000))
        PEmitterDestroy((PEmitter **)&mSource);
}
