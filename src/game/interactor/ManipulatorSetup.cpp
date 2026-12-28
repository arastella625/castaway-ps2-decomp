// The copies of the three params constructors that the tools' own constructors inline, and the
// hut tool's destructor, which inlines ObjectManipulator's. The game calls CTilePt's copies here.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/GrabManipulator.h"
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/PlaceManipulator.h"

inline InteractorModule::ObjectManipulator::~ObjectManipulator()
{
}

InteractorModule::GrabManipulator::GrabManipulatorParams::GrabManipulatorParams()
    : field_0x1c(0), mHasPos(0), mPos(0.0f)
{
    field_0x0 = 3;
}

InteractorModule::PlaceManipulator::PlaceManipulatorParams::PlaceManipulatorParams()
    : mGUID(0), field_0x20(0), field_0x24(0), field_0x28(0), mCanCancel(1)
{
    field_0x0 = 7;
}

InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams::HutPlaceManipulatorParams()
    : mGUID(0), field_0x20(0), field_0x24(0), field_0x28(0), field_0x2c(1)
{
    field_0x0 = 9;
}

InteractorModule::HutPlaceManipulator::~HutPlaceManipulator()
{
}
