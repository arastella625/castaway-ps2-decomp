#include "engine/manager/EControllerManager.h"

u32 EControllerManager::GetPlayerControllerIndex()
{
    return field_0x0;
}

// Wii: out of range gives no controller.
EController *EControllerManager::GetController(int index)
{
    EController *pad = 0;
    if (index < 2) {
        pad = _ctrlPads[index];
    }
    return pad;
}
