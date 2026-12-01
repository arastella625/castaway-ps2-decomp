#include "game/GameData.h"
#include "game/AptViewer.h"

// GenericSimCall 0x11. Only a count of 1 to 9,998 is kept; Update shows it with imuShowCount
// when it changes.
void ActionMenu::SetupHarvestCount(int count)
{
    if ((u32)(count - 1) < 9998)
        mHarvestCount = count;
}

// The interaction menu movie's backdrop, through imuSetBackdrop with "1" or "0".
void ActionMenu::SetBackdrop(bool on)
{
    _gpAptViewer->NewCallFunction("imuSetBackdrop", 0, 0, 1, on ? "1" : "0");
}
