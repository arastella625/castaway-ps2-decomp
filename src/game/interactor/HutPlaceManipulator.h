#ifndef GAME_INTERACTOR_HUTPLACEMANIPULATOR_H
#define GAME_INTERACTOR_HUTPLACEMANIPULATOR_H

#pragma interface

#include "game/interactor/ObjectManipulator.h"

namespace InteractorModule {

// Wii: HutPlaceManipulator. PS2 vtable 0x4B0A38. Its destructor (0x179BA8) is
// declared: it stores this vtable, destroys the HutPlaceManipulatorParams at +0x230, then the
// member at +0x1F0 (vptr 0x4B16D8 at +0x200) and ObjectManipulator's members.
class HutPlaceManipulator : public ObjectManipulator {
public:
    u8 mParams[0x14];        // 0x1f0  vptr 0x4B16D8 at +0x10, as in GrabManipulator
    u8 pad_0x204[0x2c];

    virtual ~HutPlaceManipulator();
    virtual void OnCreate();
    virtual void OnStart(const InteractorParams *params);
    virtual void Update(float seconds);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
};

}

#endif
