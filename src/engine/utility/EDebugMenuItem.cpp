#include "engine/utility/EDebugMenuItem.h"

#pragma implementation "engine/utility/EDebugMenuItem.h"

EDebugMenuItem::EDebugMenuItem()
{
    field_0x4 = 0;
    field_0x0 = 0;
}

void EDebugMenuItem::GetDescription(char *out, int size)
{
    *out = 0;
}

void EDebugMenuItem::GetValue(char *out)
{
    *out = 0;
}

void EDebugMenuItem::ButtonPress(EDebugMenuButton button)
{
}

void EDebugMenuItem::ButtonPress(EDebugMenuButton button, f32 amount)
{
}
