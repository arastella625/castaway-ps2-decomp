#include "game/ui/targets/s2c/MDITarget.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIReflow.h"

void MDITarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("MDI_show_callback", name) == 0) {
        mTweening = false;
    } else if (strcmp("MDI_hide_callback", name) == 0) {
        mTweening = false;
        UIReflow reflow;
        reflow.ResetVisibility("MDI", false);
        mShown = false;
    }
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

// The dialog's box: type 1, 468 wide (the Wii's is 398), the first height from the field and
// the other two 0.
int MDITarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("MDI_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    } else if (strcmp("MDI_swf_Type", name) == 0) {
        Sprintf(result, "%i", 1);
    } else if (strcmp("MDI_swf_boxWidth", name) == 0) {
        Sprintf(result, "%i", 468);
    } else if (strcmp("MDI_swf_boxHeight1", name) == 0) {
        Sprintf(result, "%i", mBoxHeight);
    } else if (strcmp("MDI_swf_boxHeight2", name) == 0) {
        Sprintf(result, "0");
    } else if (strcmp("MDI_swf_boxHeight3", name) == 0) {
        Sprintf(result, "0");
    }
    strlen(result);
    return (int)result;
}

int MDITarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("MDI_body", name) == 0) {
        if (mText != 0)
            ewcscpy(text, mText->mBody.c_str());
    } else if (strcmp("MDI_title", name) == 0) {
        if (mText != 0)
            ewcscpy(text, mText->mTitle.c_str());
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
