#include "game/ui/targets/tsc6/GOLTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"

// Wii also gives back its cursor reference after unloading; PS2 does not.
GOLTarget::~GOLTarget()
{
    UIObjectBase::popAptButtonFilter(mFilter);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x52);
    H2DTarget::ReleasePause(true);
    UIObjectBaseClean();
}
