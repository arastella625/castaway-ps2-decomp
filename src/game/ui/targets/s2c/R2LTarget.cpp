#include "game/ui/targets/s2c/R2LTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/UIDialogInline.h"

// Wii also turns off analog-only navigation, sets a UIDB flag and drops its cursor reference
// here; PS2 does none of those.
R2LTarget::~R2LTarget()
{
    if (mRecords) {
        delete[] mRecords;
        mRecords = 0;
    }
    mTotalInventory = 0;
    if (mFilter) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    UIObjectBaseClean();
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int R2LTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("R2L_TotInv", name))
        Sprintf(result, "%d", mTotalInventory);
    else if (strcmp("R2L_exists", name) == 0)
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}

void R2LTarget::Update()
{
}

void R2LTarget::onHelpDialogSelection(int selection)
{
}
