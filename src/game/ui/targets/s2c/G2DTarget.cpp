#include "game/ui/targets/s2c/G2DTarget.h"

void G2DDummyPrintf(const char *format, ...)
{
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

void G2DTarget::PushAptButtonFilters()
{
    PushAptButtonFiltersForPlayer();
}
