#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/Lot.h"

void cXObject::SetFreeWill(bool on)
{
    sFreeWill = on;
    if (GetSimulator())
        GetSimulator()->SetGlobal(0x1e, sFreeWill);
}

void cXObject::SetFreeWillClassic(bool on)
{
    sFreeWillClassic = on;
    if (GetSimulator())
        GetSimulator()->SetGlobal(0x2f, sFreeWillClassic);
}
