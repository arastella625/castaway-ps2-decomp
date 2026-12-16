// The map's iterators are built and copied by calls here, as the game does.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core/NeighborhoodCustomChar.h"

#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/Neighborhood.h"

ENeighborhoodCustomChar::ENeighborhoodCustomChar()
    : mSimDescription(0), mPersonData(eastl::less<int>(), eastl::allocator())
{
    field_0x20[0] = 0;
    field_0x20[1] = 0;
    field_0x20[2] = 0;
    field_0x20[3] = 0;
    field_0x20[4] = 0;
    field_0x20[5] = 0;
    field_0x20[6] = 0;
    mPersonData.clear();
    mSimDescription = new CasSimDescription(false);
}

ENeighborhoodCustomChar::~ENeighborhoodCustomChar()
{
    if (mSimDescription)
        delete mSimDescription;
    mSimDescription = 0;
}

void ENeighborhoodCustomChar::SetCustomSimDescription(CasSimDescription *description)
{
    if (mSimDescription)
        delete mSimDescription;
    mSimDescription = description;
}

CasSimDescription *ENeighborhoodCustomChar::GetCustomSimDescription()
{
    return mSimDescription;
}

void ENeighborhoodCustomChar::CopyFromNeighborData(Neighbor *neighbor, int first, int last)
{
    if (!neighbor || first < 0 || last >= 0x31)
        return;
    for (int i = first; i <= last; i++)
        mPersonData[i] = neighbor->GetNeighborPersonData(i);
}

void ENeighborhoodCustomChar::CopyToNeighborData(Neighbor *neighbor, int first, int last)
{
    if (!neighbor || first < 0 || last >= 0x31)
        return;
    for (int i = first; i <= last; i++)
        neighbor->SetNeighborPersonData(i, mPersonData[i]);
}
