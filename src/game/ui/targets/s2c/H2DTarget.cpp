#include "game/ui/targets/s2c/H2DTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

// PS2 keeps only the first of the Wii's three variables (H2D_MaxHoverItems and
// H2D_IsWideScreen are Wii additions).
int H2DTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("H2D_exists", name))
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}
