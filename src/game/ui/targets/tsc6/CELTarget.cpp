#include "game/ui/targets/tsc6/CELTarget.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIScreenManager.h"

CELTarget::CELTarget() : mExists(false)
{
    UI_OBJECT_FUNCTORS(CELTarget);
    mBankName = "CELTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("CEL_exists");
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x51);
}

// As TIRTarget's, for screen 0x51.
CELTarget::~CELTarget()
{
    UIScreenManager *manager = _globals.mScreenManager;
    if (manager->IsScreenManaged((UIScreenID)0x51) &&
        !manager->IsUIScreenMarkedForUnloading((UIScreenID)0x51))
        manager->UnloadUIScreen((UIScreenID)0x51);
    UIObjectBaseClean();
}

void CELTarget::SetVariable(const char *a, const char *b)
{
}

// An array, not a literal: g++ expands strcpy of a string literal inline, and the game calls
// strcpy. CELTarget and TIRTarget share one copy (0x4D4990), this file's TutorialGUIManager its
// own (0x4CFCB8): a static of each unity file in the original.
static const char sLoaded[] = "loaded";

// The movie asks CEL_exists to learn the target is loaded; other names get an empty string.
int CELTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("CEL_exists", name)) {
        strcpy(value, sLoaded);
        mExists = 1;
    }
    strlen(value);
    return (int)value;
}

int CELTarget::IsLoaded()
{
    return mExists;
}
