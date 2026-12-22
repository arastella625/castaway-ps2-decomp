#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/utility/Random.h"

// The objects run on the simulator's own random seed, kept apart from the rest of the game's.
bool cSimulator::SimulateOneTick()
{
    u32 seed = GetSRandSeed();
    SetSRandSeed(field_0xbc);
    bool ticked = TickAllObjects();
    field_0xbc = GetSRandSeed();
    SetSRandSeed(seed);
    bool timeOfDay = false;
    bool lotData = false;
    if (ticked) {
        mTicks++;
        UpdateGameTime(2, timeOfDay, lotData);
    }
    GetSimulator()->mPassiveInfluence->CheckObjects(1);
    PlanManager::GetInstanceInline()->Update();
    if (GetObjectModule()->PostSim(!ticked))
        field_0xa0 = 0;
    CheckForGameTimeChangeThresholds(timeOfDay, lotData);
    return ticked;
}
