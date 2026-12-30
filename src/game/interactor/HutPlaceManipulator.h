#ifndef GAME_INTERACTOR_HUTPLACEMANIPULATOR_H
#define GAME_INTERACTOR_HUTPLACEMANIPULATOR_H

#pragma interface

#include "game/interactor/ObjectManipulator.h"
#include "game/simulator/core/CTilePt.h"
#include "game/ui/targets/tsc6/HUTIO.h"

namespace InteractorModule {

// Wii: HutPlaceManipulator. PS2 vtable 0x4B0A38. The game calls CTilePt's copies in its
// constructor and destructor, and inlines ObjectManipulator's.
class HutPlaceManipulator : public ObjectManipulator {
public:
    // Wii: HutPlaceManipulatorParams (0x50 bytes), what OnStart hands to StartPlacement. The
    // names are ours; a field without one is only copied.
    class HutPlaceManipulatorParams : public ObjectManipulatorParams {
    public:
        int mGUID;         // 0x1c  the hut's object
        u8 field_0x20;     // 0x20
        int field_0x24;    // 0x24
        s16 field_0x28;    // 0x28
        int field_0x2c;    // 0x2c  1 from the constructor
        int field_0x30;    // 0x30
        EVec3 field_0x34;  // 0x34
        CTilePt mTile;     // 0x40  Wii +0x34
        HutRecipe *mRecipe; // 0x44
        HUTIO *mHutIO;     // 0x48
        u32 mBlueprint;    // 0x4c

        HutPlaceManipulatorParams(); // 0x179B48
    };

    // Wii: HutPlaceManipulator::CallbackData. PS2 vtable 0x4B0B30.
    class CallbackData : public Interactor::CallbackData {
    public:
        int field_0xc;     // 0x0c
        int field_0x10;    // 0x10  the params' field_0x1c
        cXObject *mObject; // 0x14  the one that was in hand

        CallbackData() : field_0xc(0), field_0x10(0), mObject(0) {}
    };

    HutPlaceManipulatorParams mParams; // 0x1f0

    void StartPlacement(const HutPlaceManipulatorParams *params); // 0x15EE00  Wii's name

    // Wii's names, by their callers (OnCommandPressed).
    void TryPlacingCurrentObject(); // 0x15F0E0
    void CancelSession();           // 0x15F2C8

    HutPlaceManipulator(); // 0x15E728
    virtual ~HutPlaceManipulator(); // 0x179BA8
    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void Update(float seconds);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
