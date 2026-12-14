#include "game/simulator/core/Commander.h"

Commander::Commander()
{
    field_0x4 = 0;
    mNext = sList;
    mID = sId++;
    sList = this;
}

Commander::~Commander()
{
    RemoveFromList(sList, this);
}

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
