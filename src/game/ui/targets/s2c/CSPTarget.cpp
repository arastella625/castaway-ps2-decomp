#include "game/ui/targets/s2c/CSPTarget.h"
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
