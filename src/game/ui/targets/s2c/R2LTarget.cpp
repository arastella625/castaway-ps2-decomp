#include "game/ui/targets/s2c/R2LTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/UIDialogInline.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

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

int sort_records_by_name(const void *a, const void *b)
{
    const R2LRecord *first = (const R2LRecord *)a;
    const R2LRecord *second = (const R2LRecord *)b;
    if (first == second)
        return 0;
    int member1 = _globals.mPlayerPerson->GetNeighbor()->GetFamily()->TestMember(first->mNeighbor->GetGUID());
    int member2 = _globals.mPlayerPerson->GetNeighbor()->GetFamily()->TestMember(second->mNeighbor->GetGUID());
    bool person1 = first->mNeighbor->mPerson != 0;
    bool person2 = second->mNeighbor->mPerson != 0;
    if (person1 && !person2)
        return -1;
    if (person2 && !person1)
        return 1;
    if (member1 && !member2)
        return -1;
    if (member2 && !member1)
        return 1;
    int order;
    if (member1 && member2) {
        order = first->mNeighbor->GetID() - second->mNeighbor->GetID();
    } else {
        order = ewcscmp(first->field_0xc.c_str(), second->field_0xc.c_str());
        if (order == 0)
            order = ewcscmp(first->field_0x10.c_str(), second->field_0x10.c_str());
    }
    return order;
}
