#include "game/GameData.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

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

// Wii's loop counts up; PS2 counts the same twelve down.
ActionMenu::~ActionMenu()
{
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x43);
    PopControllerButtonFilter();
    UIObjectBaseClean();
    for (int i = 0; i < 12; i++) {
        if (mAptStrings[i]) {
            SimsAptFreeFunc(mAptStrings[i]);
            mAptStrings[i] = 0;
        }
    }
}
