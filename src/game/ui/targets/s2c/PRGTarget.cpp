#include "game/ui/targets/s2c/PRGTarget.h"
#include "common/StringFunctions.h"

void PRGTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp(PRG_CLOSE_MENU, name) == 0 || strcmp("PRG_Cancel", name) == 0)
        Shutdown();
    else if (strcmp("PRG_CANCEL_BUTTON", name) == 0)
        OnCancelKeyPressed(name, value);
}
