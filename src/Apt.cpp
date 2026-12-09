#include "Apt.h"
#include "common/StringFunctions.h"

// Wii: names the grab after the tick, asks the game for it, then records it as input type 3.
void _addScreenGrabToSavedInputs()
{
    if (gbSavedInputsEnabled) {
        char name[16];
        sprintf(name, "%06d", gnCurTick);
        gAptFuncs.mScreenGrab(name);
        AptSavedInputRecord record;
        record.mTick = gnCurTick;
        record.mType = 3;
        gAptFuncs.mSaveInput(&record, 5);
    }
}
