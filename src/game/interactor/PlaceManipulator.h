#ifndef GAME_INTERACTOR_PLACEMANIPULATOR_H
#define GAME_INTERACTOR_PLACEMANIPULATOR_H

#pragma interface

#include "game/interactor/ObjectManipulator.h"

namespace InteractorModule {

// Wii: PlaceManipulator. PS2 vtable 0x4B0F50. Its destructor (0x1792C0) is
// implicit, like GrabManipulator's.
class PlaceManipulator : public ObjectManipulator {
public:
    // Wii: PlaceManipulatorParams (0x30 bytes), what OnStart hands to StartPlacement. The
    // constructor sets every field; only the GUID's meaning is read.
    class PlaceManipulatorParams : public ObjectManipulatorParams {
    public:
        int mGUID;       // 0x1c  the thing to place. Name ours.
        u8 field_0x20;   // 0x20
        int field_0x24;  // 0x24
        s16 field_0x28;  // 0x28
        int mCanCancel;  // 0x2c  1 from the constructor; the cancel command does nothing while it
                         //       is 0. Name ours

        PlaceManipulatorParams(); // 0x179280
    };

    // Wii: PlaceManipulator::CallbackData. PS2 vtable 0x4B1048.
    class CallbackData : public Interactor::CallbackData {
    public:
        int field_0xc;   // 0x0c
        int field_0x10;  // 0x10
        int field_0x14;  // 0x14

        CallbackData() : field_0xc(0), field_0x10(0), field_0x14(0) {}
    };

    PlaceManipulatorParams mParams; // 0x1f0

    // Wii's names, by their callers (OnCommandPressed).
    void TryPlacingCurrentObject(); // 0x15CCB8
    void CancelSession();           // 0x15CF38

    inline void StartPlacementInline(const PlaceManipulatorParams *params);
    void StartPlacement(const PlaceManipulatorParams *params); // 0x1794E8  Wii's name

    PlaceManipulator(); // 0x15C9C0
    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
