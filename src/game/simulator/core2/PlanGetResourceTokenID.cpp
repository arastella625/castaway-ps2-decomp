#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Plan.h"

// GetResource's token ID, 0 for none.
u16 Plan::GetResourceTokenID(int index) const
{
    if (index >= mResourceCount.size())
        return 0;
    const InventoryTokens *resource = 0;
    switch (index) {
    case 0:
        resource = mResource[0];
        break;
    case 1:
        resource = mResource[1];
        break;
    case 2:
        resource = mResource[2];
        break;
    case 3:
        resource = mResource[3];
        break;
    case 4:
        resource = mResource[4];
        break;
    }
    return resource ? resource->mID : 0;
}
