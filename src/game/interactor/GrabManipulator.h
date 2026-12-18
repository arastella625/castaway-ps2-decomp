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
    // Wii: GrabManipulatorParams (0x30 bytes on PS2, OnStart's block copy): two more Wii
    // bytes, words here, and a position.
    class GrabManipulatorParams : public ObjectManipulatorParams {
    public:
        int field_0x1c;      // 0x1c  Wii byte +0x19
        int mHasPos;         // 0x20  Wii byte +0x1A; OnStart moves the cursor to mPos when set
        EVec3 mPos;          // 0x24  Wii +0x1C

        GrabManipulatorParams(); // 0x178E30
    };

    GrabManipulatorParams mParams; // 0x1f0  Wii +0x1F8; vptr at +0x200

    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);

    // Wii's name; its parameter is the enum eDestroyObjectContext.
    void DestroyObjectInHand(int context); // 0x15C0C8
};

}

#endif
