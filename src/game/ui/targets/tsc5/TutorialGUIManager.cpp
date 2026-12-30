#include "game/ui/targets/tsc5/TutorialGUIManager.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

// An array, not a literal: g++ expands strcpy of a string literal inline, and the game calls
// strcpy. CELTarget and TIRTarget share one copy (0x4D4990), this file's TutorialGUIManager its
// own (0x4CFCB8): a static of each unity file in the original.
static const char sLoaded[] = "loaded";

UISimulatorSupport::TutorialGUIManager::~TutorialGUIManager()
{
    UIObjectBaseClean();
}

// TUH_exists tells the movie the target is loaded.
int UISimulatorSupport::TutorialGUIManager::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("TUH_exists", name))
        strcpy(value, sLoaded);
    strlen(value);
    return (int)value;
}

void UISimulatorSupport::TutorialGUIManager::DialogSelectionCallback(int selection)
{
    if (mCallback)
        mCallback(selection);
    mDialogOpen = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4e);
}

void UISimulatorSupport::TutorialGUIManager::DialogClosedCallback()
{
    if (mCallback)
        mCallback(-1);
    mDialogOpen = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4e);
}

UISimulatorSupport::TutorialGUIManager::TutorialGUIManager()
{
    mDialogOpen = 0;
    mCallback = 0;
    UI_OBJECT_FUNCTORS(TutorialGUIManager);
    mBankName = "TUH";
    UIObjectBaseInit();
    InstallGetVariableCommand("TUH_exists");
}
