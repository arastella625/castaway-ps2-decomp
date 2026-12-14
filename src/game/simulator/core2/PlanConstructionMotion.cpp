#include "game/simulator/core/Plan.h"

// Wii core2. Which animation building the plan uses, from the tool it needs; tool 2 made at
// object kind 0x1A has its own.
s16 Plan::GetConstructionMotion() const
{
    // The game takes 1 off the tool before cutting it to 16 bits (Wii: extsh of the result);
    // `s16 tool = GetToolUsed()` cuts first and gives different code.
    switch ((s16)(GetToolUsed() - 1) + 1) {
    case 2:
        return IsMadeAtObject(0x1A) == 0 ? 1 : 9;
    case 3:
        return 1;
    case 6:
        return 4;
    case 5:
        return 3;
    case 4:
        return 5;
    case 1:
        return 6;
    }
    return 2;
}
