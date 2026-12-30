#ifndef GAME_STATEMACHINE_DUMMYMODE_H
#define GAME_STATEMACHINE_DUMMYMODE_H

#pragma interface

#include "game/statemachine/EGameState.h"

// Wii: DummyMode, an empty game mode. PS2 vtable 0x4BF2E8, whose slots are the virtuals
// below in this order; PauseAllSounds is EGameState's.
class DummyMode : public EGameState {
public:
    DummyMode();                  // 0x2720D0
    virtual ~DummyMode();
    virtual void Init(int a);
    virtual void Update();
    virtual void Draw(ERC *a);
    virtual void Reset(int a);
};

#endif
