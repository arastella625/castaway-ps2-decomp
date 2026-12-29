#ifndef GAME_EIWALLPARTENDCAPS_H
#define GAME_EIWALLPARTENDCAPS_H

#define CTILEPT_DECLARE_ONLY
#include "game/EIWallPart.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

// Wii's names. What closes the two ends of a wall segment, one function for each kind of segment
// in _wallEndCapFnTab. An end where another wall meets this one needs no cap; at the others the
// walls of the neighbouring tiles choose between two shapes. One bit for each, two for each end.
// Each function has a file of its own because the rebuild places one jump table per file.
inline int EIWallPart::GetWallType(u8 caps)
{
    if (!caps)
        return 0;
    switch (caps) {
    case 3:
        return 1;
    case 9:
        return 7;
    case 6:
        return 8;
    case 1:
        return 2;
    case 2:
        return 3;
    case 12:
        return 6;
    case 4:
        return 4;
    case 8:
        return 5;
    }
    return 0;
}

#endif
