#include "game/level/EResource.h"
#include "game/GameData.h"
#include "game/simulator/core/EdithDialogPrimitive.h"
#include "game/ui/targets/s2c/H2DTarget.h"

// Wii: ResetDialogParameters, inlined on PS2.
inline void EdithDialogPrimitive::ResetDialogParameters()
{
    field_0x2c = BString2();
    field_0x30 = BString2();
    field_0x34 = BString2();
    field_0x38 = BString2();
    field_0x3c = BString2();
    if (field_0x40) {
        ((EResource *)field_0x40)->DelRef();
        field_0x40 = 0;
    }
    if (field_0x50) {
        ((EResource *)field_0x50)->DelRef();
        field_0x50 = 0;
    }
    if (field_0x48) {
        ((EResource *)field_0x48)->DelRef();
        field_0x48 = 0;
    }
    field_0x58 = 0;
    field_0x5a = 0;
    field_0x18 = -1;
}

// A thought balloon with a plan's picture, up for `time`; -1 is the usual 2,000.
int EdithDialogPrimitive::DoPlanThoughtBalloon(int plan, int time)
{
    ResetDialogParameters();
    if (time == -1)
        field_0x18 = 2000;
    else
        field_0x18 = time;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xc = mNumButtons <= 0;
    field_0x10 = 0;
    field_0x44 = plan;
    field_0x58 = 0x40;
    field_0x5a = 0x40;
    if (_gd.mHud)
        _gd.mHud->SpawnIntroThoughtBalloon(this);
    return 1;
}
