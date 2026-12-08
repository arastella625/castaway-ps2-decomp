#include "game/ui/targets/tsc5/TutorialGUIManager.h"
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
