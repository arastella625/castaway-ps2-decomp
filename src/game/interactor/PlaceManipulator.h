#ifndef GAME_INTERACTOR_PLACEMANIPULATOR_H
#define GAME_INTERACTOR_PLACEMANIPULATOR_H

#pragma interface

#include "game/interactor/ObjectManipulator.h"

namespace InteractorModule {

// Wii: PlaceManipulator. PS2 vtable 0x4B0F50. Its destructor (0x1792C0) is
// implicit, like GrabManipulator's.
class PlaceManipulator : public ObjectManipulator {
public:
    // Wii: PlaceManipulatorParams, what OnStart hands to StartPlacement. Not laid out.
    class PlaceManipulatorParams;

    u8 mParams[0x14];        // 0x1f0  its params; vptr 0x4B16D8 at +0x10, as in GrabManipulator

    void StartPlacement(const PlaceManipulatorParams *params); // 0x1794E8  Wii's name

    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
