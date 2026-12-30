#include "common/EGlobal.h"
#include "game/Weather.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "weather/WeatherManager.h"

// Adds one event's amounts to a total, the skin amount with them.
static inline void AddDamage(Weather::DamageEvent &total, const Weather::DamageEvent &event)
{
    for (int i = 0; i < 4; i++)
        total.amounts[i] += event.amounts[i];
}

// The weather went on while the tribe was away. Every object on the lot takes the damage of what
// blew over since it left, all at once.
void LotManager::ApplyDamageOverTimeOnLotLoad(s8 lot)
{
    if (_globals.mIgnoreDamage)
        return;
    GameTime left(Instance()->GetEpochSecondsAtLastExit(lot));
    WeatherManager *weather = GetWeatherManager();
    if (!weather)
        return;
    eastl::vector<Weather::DamageEvent, eastl::allocator> events = eastl::allocator();
    int count = weather->GetNumWeatherEvents();
    GameTime unused(0);
    WeatherManager::WeatherEvent *previous = 0;
    WeatherManager::WeatherEvent *event;
    for (int i = 0; i < count; previous = event, i++) {
        event = weather->GetWeatherEvent(i);
        if (!event)
            continue;
        if (event->mTime >= left) {
            // The one under way when the tribe left counts from then.
            if (previous && previous->mTime < left)
                weather->GetDamageEvents(previous, left, event->mTime, lot, events);
            if (i < count - 1) {
                WeatherManager::WeatherEvent *next = weather->GetWeatherEvent(i + 1);
                if (!next)
                    continue;
                weather->GetDamageEvents(event, event->mTime, next->mTime, lot, events);
            } else {
                weather->GetDamageEvents(event, event->mTime, GetSimulator()->GetCurrentGameTime(),
                    lot, events);
            }
        } else if (i == count - 1) {
            weather->GetDamageEvents(event, left, GetSimulator()->GetCurrentGameTime(), lot, events);
        }
    }

    ObjectModule *module = GetObjectModule();
    if (!module)
        return;
    Weather::DamageEvent total;
    s16 added = 0;
    for (Weather::DamageEvent *it = events.begin(); it != events.end(); ++it) {
        AddDamage(total, *it);
        added++;
    }
    if (module && added > 0) {
        int last = module->GetNumObjectsOutOfLine();
        for (int i = 0; i <= last; i++) {
            cXObject *object = module->GetObjectFromID(i);
            if (object)
                object->ApplyDamage(total, added);
        }
    }
}
