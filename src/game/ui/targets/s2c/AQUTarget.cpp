#include "game/ui/targets/s2c/AQUTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIReflow.h"

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

void AQUTarget::SetVariable(const char *name, const char *value)
{
    if (strncmp("AQU_item_tween", name, 14) == 0) {
        u32 index = 0;
        Sscanf(name + 14, "%d", &index);
        if (index < 18) {
            mItems[index].mTweening = 0;
            if (mItems[index].mUsed != 0) {
                mItems[index].field_0x0 = 0;
                mItems[index].mUsed = 0;
                mItems[index].field_0x8 = 0;
            }
        }
    } else if (strcmp("AQU_show_callback", name) == 0) {
        mTweening = false;
    } else if (strcmp("AQU_hide_callback", name) == 0) {
        mTweening = false;
        UIReflow reflow;
        reflow.ResetVisibility("AQU", false);
        mShown = false;
    }
}

int AQUTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("AQU_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}
