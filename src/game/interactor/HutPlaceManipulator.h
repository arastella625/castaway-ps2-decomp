#ifndef GAME_INTERACTOR_HUTPLACEMANIPULATOR_H
#define GAME_INTERACTOR_HUTPLACEMANIPULATOR_H

#pragma interface

#include "game/interactor/ObjectManipulator.h"

namespace InteractorModule {

// Wii: HutPlaceManipulator. PS2 vtable 0x4B0A38. The member at +0x1F0 is the Wii's
// HutPlaceManipulatorParams (an ObjectManipulatorParams, so an InteractorParams with its vptr
// at +0x10), with a CTilePt at +0x40 (Wii +0x34). The destructor (0x179BA8) calls the tile's
// out-of-line destructor (0x248BE0, ~CTilePt, as the Wii does at the same place), stores
// InteractorParams' vtable 0x4B16D8, then inlines ~ObjectManipulator (whose own copy is
// 0x178B70). Written that way it gives the opposite: GCC inlines ~CTilePt, which is inline in
// FixedWorld.h for the simulator's matched code, and calls the out-of-line ~ObjectManipulator.
class HutPlaceManipulator : public ObjectManipulator {
public:
    // Wii: HutPlaceManipulatorParams, what OnStart hands to StartPlacement.
    class HutPlaceManipulatorParams;

    u8 mParams[0x14];        // 0x1f0  vptr 0x4B16D8 at +0x10, as in GrabManipulator
    u8 pad_0x204[0x2c];

    void StartPlacement(const HutPlaceManipulatorParams *params); // 0x15EE00  Wii's name

    virtual ~HutPlaceManipulator();
    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void Update(float seconds);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
