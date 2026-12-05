#ifndef GAME_INTERACTOR_GRABMANIPULATOR_H
#define GAME_INTERACTOR_GRABMANIPULATOR_H

#pragma interface

#include "game/interactor/ObjectManipulator.h"

namespace InteractorModule {

// Wii: GrabManipulator. PS2 vtable 0x4B1060. Its destructor (0x178E70) is
// implicit: it stores ObjectManipulator's vtable, not this one, and the params member's base
// vtable 0x4B16D8 at +0x200.
class GrabManipulator : public ObjectManipulator {
public:
    u8 mParams[0x14];        // 0x1f0  Wii GrabManipulatorParams at +0x1F8; vptr at +0x10

    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
