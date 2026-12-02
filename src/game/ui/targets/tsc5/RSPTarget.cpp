#include "game/ui/targets/tsc5/RSPTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

char *RSPTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("RSP_hilite", name) == 0) {
        Sprintf(value, "%d", mHilite);
    } else if (strcmp("RSP_exists", name) == 0) {
        mExists = 1;
        strcpy(value, sLoaded);
    }
    strlen(value);
    return value;
}
