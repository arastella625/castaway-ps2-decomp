#include "game/ui/targets/s2c/CareerStats.h"
#include "game/GameData.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"

int GetMaxedCareers()
{
    int maxed = 0;
    Family *family = GetNeighborhood()->GetFamily(_gd.mSelectedFamily);
    if (family == 0)
        return -1;
    for (int i = 11; i <= 20; i++) {
        if (family->GetStatValue(i) == 9)
            maxed++;
    }
    return maxed;
}

int GetFamilyTotalPromotions()
{
    Family *family = GetNeighborhood()->GetFamily(_gd.mSelectedFamily);
    int total = 0;
    for (int i = 0; i < 10; i++) {
        total += family->GetStatValue(i + 11);
        if (total > 90)
            total = 90;
    }
    return total;
}

int GetMaxedCareersPossible()
{
    return 10;
}

int GetFamilyTotalPromotionsPossible()
{
    return 90;
}
