#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Plan.h"

// Tools 1, 2 and 3 are the inventory's kinds 1, 4 and 5: the best token of that kind the tribe
// has. 4 is always token 0x19.
s16 Plan::ResolveToolEnumToExistingToken(s16 tool) const
{
    InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
    if (inventory == 0)
        return 0;
    switch (tool) {
    case 4:
        return 0x19;
    case 1: {
        s16 token;
        if (inventory->DoesSimHaveTool(1, 0, token))
            return token;
        return 0;
    }
    case 2: {
        s16 token;
        if (inventory->DoesSimHaveTool(4, 0, token))
            return token;
        return 0;
    }
    case 3: {
        s16 token;
        if (inventory->DoesSimHaveTool(5, 0, token))
            return token;
        return 0;
    }
    case 5:
    case 6:
        return 0;
    }
    return 0;
}
