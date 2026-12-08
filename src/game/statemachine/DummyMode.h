#ifndef GAME_STATEMACHINE_DUMMYMODE_H
#define GAME_STATEMACHINE_DUMMYMODE_H

#pragma interface

#include "game/statemachine/EGameState.h"
#include "base/core/engine/dependencies/EAHeap.h"

inline void EGameState::operator delete(void *p)
{
    MainHeap()->Free(p);
}

// Wii: DummyMode, an empty game mode. PS2 vtable 0x4BF2E8, whose slots are the virtuals
// below in this order; PauseAllSounds is EGameState's.
class DummyMode : public EGameState {
public:
    virtual ~DummyMode();
    virtual void Init(int a);
    virtual void Update();
    virtual void Draw(ERC *a);
    virtual void Reset(int a);
};

#endif
