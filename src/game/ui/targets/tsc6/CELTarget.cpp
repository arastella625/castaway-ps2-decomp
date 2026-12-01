#include "game/ui/targets/tsc6/CELTarget.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

void CELTarget::SetVariable(const char *a, const char *b)
{
}

// An array, not a literal: g++ expands strcpy of a string literal inline, and the game calls
// strcpy. CELTarget and TIRTarget share one copy (0x4D4990), this file's TutorialGUIManager its
// own (0x4CFCB8): a static of each unity file in the original.
static const char sLoaded[] = "loaded";

// The movie asks CEL_exists to learn the target is loaded; other names get an empty string.
char *CELTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("CEL_exists", name)) {
        strcpy(value, sLoaded);
        mExists = 1;
    }
    strlen(value);
    return value;
}
