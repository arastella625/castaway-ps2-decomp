#include "game/ui/targets/tsc6/CLPTarget.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp). The game's copies are
// shared across the unity file: 0x4D4990, 0x4D49A0 and 0x4D49B8.
static const char sLoaded[] = "loaded";
static const char sTrue[] = "1";
static const char sFalse[] = "0";

// The grid's layout for the movie. PS2 drops the Wii's grid reset after BBS_iniSelect.
char *CLPTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x80);
    memset(value, 0, 0x80);
    if (UIObjectBase::varcmp("BBS_exists", name))
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("BBS_config", name))
        Sprintf(value, "%d", 7);
    else if (UIObjectBase::varcmp("BBS_iniSelect", name))
        Sprintf(value, "%d_%02d", 0, mSelection);
    else if (UIObjectBase::varcmp("BBS_horiz", name))
        strcpy(value, sTrue);
    else if (UIObjectBase::varcmp("BBS_noTitle", name))
        strcpy(value, sTrue);
    else if (UIObjectBase::varcmp("BBS_OpenAsChild", name))
        strcpy(value, sFalse);
    strlen(value);
    return value;
}
