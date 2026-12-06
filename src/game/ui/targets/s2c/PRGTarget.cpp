#include "game/ui/targets/s2c/PRGTarget.h"
#include "common/StringFunctions.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

PRGTarget::~PRGTarget()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    if (mLoaded)
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x2b);
    UIObjectBaseClean();
}

void PRGTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp(PRG_CLOSE_MENU, name) == 0 || strcmp("PRG_Cancel", name) == 0)
        Shutdown();
    else if (strcmp("PRG_CANCEL_BUTTON", name) == 0)
        OnCancelKeyPressed(name, value);
}
