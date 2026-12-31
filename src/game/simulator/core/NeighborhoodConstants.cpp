#include "game/simulator/core/NeighborhoodConstants.h"

#include "game/simulator/core/FloatConstants.h"

void NeighborhoodConstants::UpdateConstants()
{
    u32 file = GetFileID();
    s16 id = GetID();
    FloatConstants *table = new FloatConstantsQuickData;
    ConsoleAutoRefCount<FloatConstants> constants(table);
    if (table)
        table->AddRef();
    if (file != 0xffffffff)
        constants->Load(file, id);
    gArchValueMultiplier = constants->Get("architecture value multiplier", 0.7f, true);
    gNewFamilyStartHour = (int)constants->Get("new family start hour", 7.0f, true);
    gPerfectFriendCount = constants->Get("perfect family friend count", 15.0f, true);
    gHouseSizeWeight = constants->Get("weight of house size in overall score", 3.0f, true);
    gMoneyForNewFamily = (int)constants->Get("money for new family", 20000.0f, true);
    gYardScoreMultiplier = constants->Get("yard score multiplier", 0.33f, true);
}
