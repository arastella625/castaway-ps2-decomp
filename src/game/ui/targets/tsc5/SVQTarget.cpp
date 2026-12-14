#include "game/ui/targets/tsc5/SVQTarget.h"
#include "base/core/ewcs.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"

// An array, not a literal, so that strcpy is called (see TutorialGUIManager.cpp).
static const char sLoaded[] = "loaded";

void SVQTarget::SetVariable(const char *a, const char *b)
{
}

void SVQTarget::Update()
{
}


int SVQTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("SVQ_exists", name)) {
        mExists = 1;
        strcpy(value, sLoaded);
    }
    strlen(value);
    return (int)value;
}

// Copies the first eight characters of the name and never uses them; the text is empty.
SVQTarget::~SVQTarget()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    UIObjectBaseClean();
}

int SVQTarget::GetLocalizable(const char *name)
{
    char key[0x100];
    strncpy(key, name, 8);
    key[8] = 0;
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
