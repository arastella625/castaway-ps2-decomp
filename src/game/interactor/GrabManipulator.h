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
        bool field_0x1c;     // 0x1c  Wii byte +0x19
        int mHasPos;         // 0x20  Wii byte +0x1A; OnStart moves the cursor to mPos when set
        EVec3 mPos;          // 0x24  Wii +0x1C

        GrabManipulatorParams(); // 0x178E30
    };

    // Wii: GrabManipulator::CallbackData. PS2 vtable 0x4B1158.
    class CallbackData : public Interactor::CallbackData {
    public:
        bool field_0xc;     // 0x0c  the params' field_0x1c; PCTTarget passes it on as a bool
        cXObject *mObject;  // 0x10
        int field_0x14;     // 0x14

        CallbackData(bool a) : field_0xc(a), mObject(0), field_0x14(0) {}
        CallbackData(bool a, cXObject *object) : field_0xc(a), mObject(object), field_0x14(0) {}
    };

    GrabManipulatorParams mParams; // 0x1f0  Wii +0x1F8; vptr at +0x200
    // The frame of the last press of commands 1 and 4, so that one press acts once. PS2 only;
    // name ours.
    u32 mLastPressFrame; // 0x220

    void CancelCurrentGrab();               // 0x179090
    void TryRemoveCurrentObjectFromWorld(); // 0x179148
    int CanPickupObject(cXObject *object);  // 0x1791F8
    // Wii: eDestroyObjectContext. Names ours: what the undo command is to be.
    enum eDestroyObjectContext {
        kDestroyNoUndo = 0,
        kDestroyPlain = 1,   // 0x65
        kDestroyForFunds = 2, // 0x67, with the object's value
        kDestroyThird = 3    // 0x6a
    };
    void DestroyObjectInHand(eDestroyObjectContext context); // 0x15C0C8
    void DropCurrentObject();               // 0x15C240
    void TryGrabbingWorldObject();          // 0x15B990
    void TryGrabbingWorldObjectFromId(s16 id); // 0x15BB18
    bool OnUndoButton();                    // 0x15C3D8  Wii's name, from OnCommandPressed

    GrabManipulator(); // 0x15B550
    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);

};

}

#endif
