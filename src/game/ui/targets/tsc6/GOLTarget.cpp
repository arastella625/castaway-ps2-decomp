#include "game/ui/targets/tsc6/GOLTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// Wii also gives back its cursor reference after unloading; PS2 does not.
GOLTarget::~GOLTarget()
{
    UIObjectBase::popAptButtonFilter(mFilter);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x52);
    H2DTarget::ReleasePause(true);
    UIObjectBaseClean();
}

static const char sLoaded[] = "loaded";

int GOLTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("GOL_exists", name)) {
        strcpy(result, sLoaded);
    } else if (varcmp(name, "GOL_initialTab")) {
        Sprintf(result, "%d", mTab);
    } else if (varcmp(name, "GOL_totalTabs")) {
        Sprintf(result, "%d", 6);
    } else if (varcmp(name, "GOL_totalUnlockedTabs")) {
        int count = 0;
        for (int i = 0; i < 6; i++) {
            if (mTabs[i]->mUnlocked)
                count++;
        }
        Sprintf(result, "%d", count);
    } else if (varcmp(name, "GOL_pageCount")) {
        Sprintf(result, "%d", mTabs[mTab]->mPageCount);
    } else if (varcmp(name, "GOL_currentPage")) {
        Sprintf(result, "%d", mTabs[mTab]->mCurrentPage);
    }
    strlen(result);
    return (int)result;
}
