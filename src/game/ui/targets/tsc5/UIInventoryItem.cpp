#include "game/ui/targets/tsc5/UIInventoryItem.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"

// "Owned by" and the owner's full name, for an item with an owner; false for one without.
bool UIInventoryItem::GetOwnerInfo(u16 *text)
{
    if (mItem->GetOwnerID() <= 0)
        return false;
    if (text) {
        ELocString label = _globals.GetPDAString("info_owned_by");
        ewcscpy(text, label);
        Neighbor *owner = GetNeighborhood()->FindNeighborByID(mItem->GetOwnerID());
        if (owner) {
            BString2 name;
            owner->mSelector->GetUserFullName(name);
            ewcscat(text, name.c_str());
        }
    }
    return true;
}
