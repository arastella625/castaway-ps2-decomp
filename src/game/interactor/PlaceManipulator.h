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

    // Wii: PlaceManipulator::CallbackData. PS2 vtable 0x4B1048.
    class CallbackData : public Interactor::CallbackData {
    public:
        int field_0xc;   // 0x0c
        int field_0x10;  // 0x10
        int field_0x14;  // 0x14

        CallbackData() : field_0xc(0), field_0x10(0), field_0x14(0) {}
    };

    u8 mParams[0x14];        // 0x1f0  its params; vptr 0x4B16D8 at +0x10, as in GrabManipulator
    u8 pad_0x204[0x18];
    int field_0x21c;         // 0x21c  the cancel command does nothing while it is 0

    // Wii's names, by their callers (OnCommandPressed).
    void TryPlacingCurrentObject(); // 0x15CCB8
    void CancelSession();           // 0x15CF38

    void StartPlacement(const PlaceManipulatorParams *params); // 0x1794E8  Wii's name

    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
