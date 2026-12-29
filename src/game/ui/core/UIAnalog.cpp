#include "game/ui/core/UIAnalog.h"
#include "common/StringFunctions.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"

static const char sLoaded[] = "loaded";

UIAnalog::UIAnalog()
{
    UI_OBJECT_FUNCTORS(UIAnalog);
    mBankName = "UIAnalog";
    UIObjectBaseInit();
    InstallGetVariableCommand("UIAnalog_exists");
    InstallGetVariableCommand("LeftAnalog_X");
    InstallGetVariableCommand("LeftAnalog_Y");
    InstallGetVariableCommand("RightAnalog_X");
    InstallGetVariableCommand("RightAnalog_Y");
}

// A stick's axis as text; the string is the movie's to free.
int UIAnalog::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    u32 filter = _globals.mAptViewer->GetCurrentAptButtonFilter();
    if (strcmp("RightAnalog_X", name) == 0) {
        f32 position = controller->GetStick(1, 0, filter);
        SPRINTF_FLOAT(value, "%f", position);
    } else if (strcmp("RightAnalog_Y", name) == 0) {
        f32 position = controller->GetStick(1, 1, filter);
        SPRINTF_FLOAT(value, "%f", position);
    } else if (strcmp("LeftAnalog_X", name) == 0) {
        f32 position = controller->GetStick(0, 0, filter);
        SPRINTF_FLOAT(value, "%f", position);
    } else if (strcmp("LeftAnalog_Y", name) == 0) {
        f32 position = controller->GetStick(0, 1, filter);
        SPRINTF_FLOAT(value, "%f", position);
    } else if (strcmp("UIAnalog_exists", name) == 0)
        strcpy(value, sLoaded);
    strlen(value);
    return (int)value;
}

UIAnalog::~UIAnalog()
{
    UIObjectBaseClean();
}
