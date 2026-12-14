#include "game/ui/targets/cas/CAFTarget.h"

void CAFTarget::HideFlashUIScreen()
{
    if (mFlags[14]) {
        mFlags.setFlag(14, false);
        AptViewer_CallFunction("cafHide", 0, 0, 0, 0);
    }
}

void CAFTarget::RefreshFlashUIScreen()
{
    if (!mFlags[14])
        mFlags.setFlag(14, true);
    AptViewer_CallFunction("cafRefresh", 0, 0, 0, 0);
}
