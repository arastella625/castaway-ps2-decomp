#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "weather/WeatherManager.h"
#include "common/EGlobal.h"

// What a trip to another lot does to the clock and the weather, then to the lot's objects.
// from is the lot the Sim left (person data 0x2B), to the one just loaded, and way the
// transition used, 0 for none (the map screen). ChangeHouseLoadHouse::Update and
// LiveModeInitState::Update call it once the lot is in memory.
void LotManager::PerformLotToLotTransition(s16 simID, s8 from, s8 to, s8 way)
{
    s16 energy = 0;
    float hours = 0.0f;
    s16 hygiene = 0;

    if (way > 0)
        mTransition->GetTransitionCost(way, simID, energy, hours, hygiene);
    else
        mTransition->BuildTransitionList(from, to, simID, energy, hours, &hygiene, 0);

    if (hours > 0.0f) {
        s16 wholeHours = (int)hours;
        s16 minutes = (s16)(int)(hours * 60.0f) % 60;
        GameTime time(GetSimulator()->GetCurrentGameTime());
        for (int i = 0; i < wholeHours; i++) {
            time.AddTime(0, 0, 0, 1, 0, 0);
            GetWeatherManager()->AdvanceTime(time);
        }
        if (minutes > 0) {
            time.AddTime(0, 0, 0, 0, minutes, 0);
            GetWeatherManager()->AdvanceTime(time);
        }
        time = GetSimulator()->GetCurrentGameTime();
        time.AddTime(0, 0, 0, wholeHours, minutes, 0);
        GetSimulator()->SetGameTime(time);
        GetWeatherManager()->SetCurrentTime(time);
    }
    ApplyDamageOverTimeOnLotLoad(to);
    Globs::pEORGlobals->SetTransitionID(0);
}
