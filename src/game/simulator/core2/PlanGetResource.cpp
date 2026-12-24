#include "game/simulator/core/Plan.h"

// Wii: Plan::GetResource, which the callers in Plan.cpp inline.
const InventoryTokens *Plan::GetResourceOutOfLine(int index) const
{
    return GetResource(index);
}
