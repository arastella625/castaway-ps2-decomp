#include "game/ui/targets/s2c/CSPTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

extern const u32 CSP_JobIconIds[4]; // 0x4CEA20, Wii's name
static const char CSP_JobIcon[] = "CSP_JobIcon";

// Person data 0x20 is the job: 1, 2, 4 and 5 have an icon.
void CSPTarget::SetupJob(Neighbor *neighbor)
{
    mJob = neighbor->GetNeighborPersonData(0x20);
    switch (mJob) {
    case 1:
        mJob = 0;
        break;
    case 2:
        mJob = 1;
        break;
    case 4:
        mJob = 2;
        break;
    case 5:
        mJob = 3;
        break;
    default:
        mJob = 4;
        break;
    }
    if (mJob != 4)
        Install2DObject(CSP_JobIcon, CSP_JobIconIds[mJob], 0);
    mIsMale = neighbor->mPerson->IsMale();
}

// Each tab's icon, lit while it is the open one. A pet has one tab, so its last tab's icon goes
// in the first place.
void CSPTarget::ChangeSelectedTab(eTabs tab, bool selected)
{
    switch (tab) {
    case kTab0:
        if (selected)
            Install2DObject("CSP_TabIcon0", 0x6C2DE84F, 0);
        else
            Install2DObject("CSP_TabIcon0", 0xA87EAD52, 0);
        break;
    case kTab1:
        if (selected)
            Install2DObject("CSP_TabIcon1", 0xA6572A1E, 0);
        else
            Install2DObject("CSP_TabIcon1", 0xCF14D7A6, 0);
        break;
    case kTab2:
        if (UISimulatorSupport::SelectedSimIsPet()) {
            if (selected)
                Install2DObject("CSP_TabIcon0", 0x267C6745, 0);
            else
                Install2DObject("CSP_TabIcon0", 0x68D8B4DB, 0);
        } else {
            if (selected)
                Install2DObject("CSP_TabIcon2", 0x81C087D2, 0);
            else
                Install2DObject("CSP_TabIcon2", 0x50742F54, 0);
        }
        break;
    }
    mTab = tab;
}
