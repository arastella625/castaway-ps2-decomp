#include "game/ui/targets/tsc5/SWSTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "base/core/ewcs.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/StringFunctions.h"

// Wii also drops the cursor's visibility reference and destroys its WiiMote interactor here.
SWSTarget::~SWSTarget()
{
    PopControllerButtonFilter();
    CleanupSimSwitcherAllocations();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4c);
    UIObjectBaseClean();
}

void SWSTarget::PopControllerButtonFilter()
{
    if (mButtonFilter) {
        _globals.mAptViewer->PopAptButtonFilter(mButtonFilter);
        mButtonFilter = 0;
        _globals.mScreenManager->SetHandlesInput((UIScreenID)0x4c, false);
    }
}

void SWSTarget::CleanupSimSwitcherAllocations()
{
    for (int row = 0; row < 6; row++) {
        for (int i = 0; i < 9; i++) {
            SWSRecord *record = mRecords[row][i];
            if (record) {
                delete record;
                mRecords[row][i] = 0;
            }
        }
    }
}

// The row's first entry is the Sim; "SWS_aqn_<n>" is entry n + 1 of the row.
int SWSTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("SWS_title", name)) {
        SWSRecord *record = mRecords[mRow][0];
        if (record)
            ewcscpy(text, record->mText.c_str());
    } else if (UIObjectBase::varcmp("SWS_action", name)) {
        SWSRecord *record = mRecords[mRow][mColumn];
        if (record)
            ewcscat(text, record->mText.c_str());
    } else if (!strncmp("SWS_aqn_", name, 8)) {
        SWSRecord *record = mRecords[mRow][AtoI(name + 8) + 1];
        if (record)
            ewcscpy(text, record->mText.c_str());
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
