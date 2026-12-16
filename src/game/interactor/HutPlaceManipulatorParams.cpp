// A whole tile. The constructor here calls CTilePt's, which CTilePt.h has inline, so this file
// declares the class without the bodies and keeps that header out.
#define GAME_SIMULATOR_CORE_CTILEPT_H
#include "common/types.h"

class CTilePt {
public:
    s8 mX;     // 0x00
    s8 mY;     // 0x01
    s8 mLevel; // 0x02

    CTilePt(); // 0x248AC0
};

#include "game/interactor/HutPlaceManipulator.h"

InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams::HutPlaceManipulatorParams()
    : field_0x1c(0), field_0x20(0), field_0x24(0), field_0x28(0), field_0x2c(1)
{
    field_0x0 = 9;
}
