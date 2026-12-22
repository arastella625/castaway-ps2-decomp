#include "engine/resource/ERAmbientScore.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "weather/WeatherManager.h"

// Placements 6 to 9 are for one level of wind and 10 to 13 for one of rain. Any other sound may
// be kept out of the rain (flag 0x10) or of strong wind (0x20).
int AmbientScorePlayer::SoundAllowedByWeatherState(const ERAmbientSound *sound) const
{
    WeatherManager *weather = GetWeatherManager();
    int wind = weather->GetWindLevelForAmbientSound();
    int rain = weather->GetRainLevelForAmbientSound();
    switch (sound->mPlacement) {
    case 6:
        if (wind != 1)
            return 0;
        break;
    case 7:
        if (wind != 2)
            return 0;
        break;
    case 8:
        if (wind != 3)
            return 0;
        break;
    case 9:
        if (wind != 4)
            return 0;
        break;
    case 10:
        if (rain != 1)
            return 0;
        break;
    case 11:
        if (rain != 2)
            return 0;
        break;
    case 12:
        if (rain != 3)
            return 0;
        break;
    case 13:
        if (rain != 4)
            return 0;
        break;
    default:
        if ((sound->mFlags & 0x10) && rain >= 1)
            return 0;
        if ((sound->mFlags & 0x20) && wind >= 3)
            return 0;
        break;
    }
    return 1;
}
