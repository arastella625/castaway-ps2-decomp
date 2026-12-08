#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "common/StringFunctions.h"

void CASTargetTSC6::HideFlashUIScreen()
{
    AptViewer_CallFunction("cmuHide", 0, 0, 0, 0);
}

// The Wii's version also sizes the pointer grid.
void CASTargetTSC6::RefreshCurrentScreen()
{
    char screen[0x10];
    Sprintf(screen, "%d", mScreen);
    const char *const args[] = { mScreenName, screen };
    AptViewer_CallFunction("cmuRefresh", 0, 0, 2, args);
}
