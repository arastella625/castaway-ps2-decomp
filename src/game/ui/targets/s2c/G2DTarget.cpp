#include "game/ui/targets/s2c/G2DTarget.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

void G2DDummyPrintf(const char *format, ...)
{
}

// While the dialog is up it holds the button filters and its screen (0x36).
G2DTarget::~G2DTarget()
{
    m_bInitComplete = false;
    if (mActive) {
        PopAptButtonFilters();
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x36);
        _gd.mG2DShown = false;
    }
    UIObjectBaseClean();
}

void G2DTarget::HideDialog()
{
    if (mState != 3) {
        G2DDummyPrintf("G2DTarget::HideDialog - can only hide when dialog is visible");
        return;
    }
    if (!field_0xc8)
        field_0x138 = 0;
    field_0x130 = 0;
    field_0x134 = 0;
    mState = 4;
}

void G2DTarget::HideDialogRunCallbacks()
{
    if (mState != 3) {
        G2DDummyPrintf("G2DTarget::HideDialogRunCallbacks - can only hide when dialog is not visible");
        return;
    }
    mState = 4;
}

bool G2DTarget::IsG2DActive() const
{
    return mActive;
}

bool G2DTarget::IsG2DSpawned() const
{
    return mSpawned;
}

// From state 5 to 6. Wii skips the cursor call when a _globals byte (+0x3B7) is set and calls
// DelVisibilityRef; PS2 has no test and calls the function at 0x2803B0.
void G2DTarget::UnloadUI()
{
    if (mState != 5)
        return;
    mState = 6;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x36);
    _gd.mG2DShown = false;
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "G2DTarget::UnloadUI");
}

void G2DTarget::PushAptButtonFilters()
{
    PushAptButtonFiltersForPlayer();
}
