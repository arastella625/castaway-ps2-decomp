#include "game/ui/targets/tsc6/CLPTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp). The game's copies are
// shared across the unity file: 0x4D4990, 0x4D49A0 and 0x4D49B8.
static const char sLoaded[] = "loaded";
static const char sTrue[] = "1";
static const char sFalse[] = "0";

// The grid's layout for the movie. PS2 drops the Wii's grid reset after BBS_iniSelect.
int CLPTarget::GetVariable(const char *name)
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
    return (int)value;
}

// The picker's titles from the PDA strings; the item title follows the selection. An unknown
// name gives no string at all.
// The base's tables go first here, then the screen (0x30), the filter and the cursor.
CLPTarget::~CLPTarget()
{
    UIObjectBaseClean();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x30);
    UIObjectBase::popAptButtonFilter(mFilter);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "CLPTarget::~CLPTarget");
}

int CLPTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (UIObjectBase::varcmp("BBS_title", name)) {
        ewcscpy(text, _globals.GetPDAString("header_clothing_plan"));
    } else if (UIObjectBase::varcmp("BBS_item", name)) {
        ewcscpy(text, _globals.GetPDAString(CLPIconDataTable[mSelection].mTitle));
    } else if (UIObjectBase::varcmp("BBS_section0", name)) {
        ewcscpy(text, _globals.GetPDAString("header_clothing_plan"));
    } else {
        return 0;
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}
