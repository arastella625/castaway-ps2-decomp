#define COMMANDER_INLINE
#include "game/simulator/core/Commander.h"

int Commander::DoCommand(s16 command, int arg)
{
    return 0;
}

int GlobalDispatch(s16 command, int arg)
{
    int handled = 0;
    Commander *next;
    for (Commander *commander = Commander::sList; commander; commander = next) {
        next = commander->mNext;
        if (commander->DoCommand(command, arg))
            handled = 1;
    }
    return handled;
}
