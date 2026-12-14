#include "game/ui/targets/s2c/R2LTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int R2LTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("R2L_TotInv", name))
        Sprintf(result, "%d", mTotalInventory);
    else if (strcmp("R2L_exists", name) == 0)
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}

void R2LTarget::Update()
{
}
