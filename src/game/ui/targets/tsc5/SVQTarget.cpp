#include "game/ui/targets/tsc5/SVQTarget.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

// An array, not a literal, so that strcpy is called (see TutorialGUIManager.cpp).
static const char sLoaded[] = "loaded";

void SVQTarget::SetVariable(const char *a, const char *b)
{
}

void SVQTarget::Update()
{
}


char *SVQTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("SVQ_exists", name)) {
        mExists = 1;
        strcpy(value, sLoaded);
    }
    strlen(value);
    return value;
}
