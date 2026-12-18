#include "game/ui/targets/tsc5/PAZTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

// Wii also turns off the Apt viewer's analog-only navigation here; PS2 doesn't.
PAZTarget::~PAZTarget()
{
    sInitialSelectedItem_Root = mSelectedItem;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x33);
    UIObjectBaseClean();
    popAptButtonFilter(mFilter);
    mFilter = 0;
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PAZTarget::~PAZTarget");
}

// Wii's name: the movie is ready once its screen has left the screen manager's list.
bool PAZTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x33) == 0;
}
