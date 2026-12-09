#include "game/ui/targets/tsc5/SWSTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

// Wii also drops the cursor's visibility reference and destroys its WiiMote interactor here.
SWSTarget::~SWSTarget()
{
    PopControllerButtonFilter();
    CleanupSimSwitcherAllocations();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4c);
    UIObjectBaseClean();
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
