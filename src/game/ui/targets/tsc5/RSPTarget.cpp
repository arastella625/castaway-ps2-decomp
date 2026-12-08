#include "game/ui/targets/tsc5/RSPTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int RSPTarget::GetVariable(const char *name)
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
    return (int)value;
}

// The test is the source's: with a bare delete[] the store of 0 is made on both paths.
RSPTarget::~RSPTarget()
{
    if (mEntries) {
        delete[] mEntries;
        mEntries = 0;
    }
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x3e);
    UIObjectBaseClean();
}
