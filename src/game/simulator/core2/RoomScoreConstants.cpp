#include "game/simulator/core2/RoomScoreConstants.h"

#include "game/simulator/core/FloatConstants.h"

void RoomScoreConstants::UpdateConstants()
{
    int file = GetFileID();
    s16 id = GetID();
    FloatConstants *table = FloatConstants::CreateInstance();
    ConsoleAutoRefCount<FloatConstants> constants(table);
    if (table)
        table->AddRef();
    constants->Load(file, id);
    sLightContributionFactor = constants->Get("object light contribution factor", 30.0f, true);
    sAreaScoreClip = constants->Get("area clip to score", 60.0f, true);
    sAreaScoreLowLimit = constants->Get("area score for zero tiles", -30.0f, true);
    f32 area = constants->Get("area score for clip tile", 30.0f, true);
    sLightScoreLowLimit = constants->Get("light score for 0.0", -20.0f, true);
    f32 light = constants->Get("light score for 1.0", 20.0f, true);
    sEffectiveAreaLowClip = constants->Get("room impact effective area min", 10.0f, true);
    sEffectiveAreaHighClip = constants->Get("room impact effective area max", 45.0f, true);
    sRoomImpactMultiplier = constants->Get("room impact multiplier", 10.0f, true);
    sOutdoorBadMultiplier = constants->Get("outdoor room impact factor", 2.0f, true);
    sOutdoorGoodMultiplier = constants->Get("outdoor good object count factor", 1.0f, true);
    sOutdoorObjectDivisor = constants->Get("outdoor object divisor", 3.0f, true);
    sOutdoorDaylightBonus = constants->Get("outdoor daylight bonus", 0.0f, true);
    sOutdoorDawnDuskBonus = constants->Get("outdoor dawn/dusk bonus", -20.0f, true);
    sOutdoorNightBonus = constants->Get("outdoor nighttime bonus", -50.0f, true);
    sFloorScoreLowLimit = constants->Get("floor score for 0%", -40.0f, true);
    f32 floor = constants->Get("floor score for 100%", 0.0f, true);
    sWallScoreLowLimit = constants->Get("wall score for 0%", -40.0f, true);
    f32 wall = constants->Get("wall score for 100%", 0.0f, true);
    sAreaScoreRange = area - sAreaScoreLowLimit;
    sLightScoreRange = light - sLightScoreLowLimit;
    sWallScoreRange = wall - sWallScoreLowLimit;
    sFloorScoreRange = floor - sFloorScoreLowLimit;
}
