#include "game/ui/targets/tsc5/PERTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";
static const char sFalse[] = "0";

void PERTarget::Update()
{
}

// The movie counts its tabs from 0; the screen's own numbers skip 4. Tab 6 is the first again.
void PERTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("PER_set_tab", name) == 0) {
        int tab = AtoI(value);
        int tabs[7] = { 0, 1, 2, 3, 5, 6, 0 };
        set_tab(tabs[tab]);
    }
}

int PERTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    *result = 0;
    if (strcmp("PER_exists", name) == 0) {
        mLoaded = 1;
        strcpy(result, sLoaded);
    } else if (strcmp("PER_pet_test", name) == 0) {
        strcpy(result, sFalse);
    }
    strlen(result);
    return (int)result;
}

// No text of its own: an empty string, whatever the name.
int PERTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    *text = 0;
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * 2);
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Wii's name: the movie is ready once its screen has left the screen manager's list.
bool PERTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x34) == 0;
}
