#include "common/EGlobal.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"
#include "weather/WeatherManager.h"

extern f32 aspirationDec; // 0x510960  Wii's name

const f32 kPerTick = 1.0f / 720.0f;

// One tick of a Sim's motives. While motive 11 is negative (asleep) the second eight decays count.
void Motives::Sim()
{
    int offset = 0;
    IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
    if (mMotives[11] < 0.0f)
        offset = 8;
    else
        goals->IsCompleted(2, 3, 2);
    mMotives[5] += mDecay[offset + 3] * kPerTick;
    if (mPerson->GetNeighbor()->mPersonData[0x28] == 1) {
        if (mMotives[7] <= -90.0f)
            mMotives[7] += mDecay[offset] * (kPerTick * 0.1f);
        else
            mMotives[7] += mDecay[offset] * kPerTick;
    } else {
        mMotives[7] += mDecay[offset] * kPerTick;
        if (mMotives[7] <= -75.0f)
            mMotives[7] = -75.0f;
    }
    mMotives[8] += mDecay[offset + 4] * kPerTick;
    mMotives[9] += mDecay[offset + 2] * kPerTick;
    mMotives[14] += mDecay[offset + 5] * kPerTick;
    mMotives[15] += mDecay[offset + 6] * kPerTick;
    f32 comfort = mDecay[offset + 1] * kPerTick;
    f32 rain = 0.0f;
    f32 wind = 0.0f;
    if (GetWeatherManager()->IsRaining())
        rain = GetWeatherManager()->GetRainLevel();
    if (!GetWeatherManager()->IsWindDisabled())
        wind = GetWeatherManager()->GetWindLevel();
    // Rooms keep the wind out, and with a roof the rain.
    if (wind > 0.0f || rain > 0.0f) {
        u16 id = mPerson->GetRoom();
        if (id) {
            Room *room = GetRoomManager()->GetRoom(id);
            if (room) {
                if (room->mEnclosed > 0 && room->mRoofed > 0) {
                    rain = 0.0f;
                    wind = 0.0f;
                } else if (room->mEnclosed > 0) {
                    wind *= 0.5f;
                }
            }
        }
    }
    if (rain > 0.0f) {
        CTilePt tile = mPerson->GetCTilePt();
        if (!GetFixedWorld()->OutOfBounds(tile) && GetFixedWorld()->HasRoof(tile))
            rain = 0.0f;
    }
    if (rain > 0.0f) {
        if (mPerson->field_0x218 == 1)
            rain *= 0.75f;
        else if (mPerson->field_0x218 == 2)
            rain *= 0.5f;
    }
    mMotives[4] = rain;
    mMotives[6] += comfort + comfort * (rain + wind);
    u16 current = mPerson->mCurrentRoom;
    if (current != 0xfffb)
        mMotives[13] = RoomManager::GetRoomManager()->GetRoomEnvironmentScore(current);
    if (mMotives[0] > -80.0f)
        mMotives[0] -= aspirationDec * ((1.0f / 30.0f) * (1.0f / 5.0f));
    Cleanup();
}
