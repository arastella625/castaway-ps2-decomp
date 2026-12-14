#include "game/ui/targets/tsc5/NV5Target.h"

// Tool mode silences the catalog's browse sound; leaving it puts the sound back. The name list
// called 0x2E4D60 EnterToolMode too; the Wii's ExitToolMode is this body.
void NV5Target::EnterToolMode()
{
    mToolMode = 1;
    UnInstallAudio("CAT_SND_BROWSE");
}

void NV5Target::ExitToolMode()
{
    mToolMode = 0;
    InstallAudio("CAT_SND_BROWSE", 0x64AC15);
}
