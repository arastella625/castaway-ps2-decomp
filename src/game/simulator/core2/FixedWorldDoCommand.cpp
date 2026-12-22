// The game calls CTilePt's constructor and destructor here, where core's files inline them.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/FixedWorld.h"

int cFixedWorld::DoCommand(s16 command, int arg)
{
    switch (command) {
    case 0x86:
        ComputeRooms(arg);
        return 1;
    case 0x98: {
        // The offset's x is the argument's high half and y the low one.
        CTilePt offset(((s16 *)&arg)[1], ((s16 *)&arg)[0], 0);
        OffsetWorld(offset);
        return 1;
    }
    }
    return 0;
}
