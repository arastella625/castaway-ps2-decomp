#include "game/ui/targets/tsc5/NumericalInputSpinner.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"

UISimulatorSupport::NumericalInputSpinner::NumericalInputSpinner() : field_0x0(0)
{
}

void UISimulatorSupport::NumericalInputSpinner::NotifyInputHappened()
{
    field_0x0++;
}

s32 UISimulatorSupport::NumericalInputSpinner::GetFramesPressed()
{
    return field_0x0;
}

// The count of frames held starts again once neither command 3 nor 4 is down through the filter.
void UISimulatorSupport::NumericalInputSpinner::Update(u32 filter)
{
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (!controller->GetCmdDown(3, filter) && !controller->GetCmdDown(4, filter))
        field_0x0 = 0;
}
