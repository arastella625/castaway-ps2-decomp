#include "game/GameData.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"

bool HoodManager::MoveInFamily(int house, Family *family)
{
    if (GetNeighborhood()->MoveIn(family, house, true) == 0) {
        family->SetFunds(0);
        family->SaveFamily(Globs::pNghResFile, GetSaveFileVersion());
        family->SetJustMovedIn(true);
        HoodManager::UnmarkFamilyForDeletion(house, family);
        return true;
    }
    return false;
}
