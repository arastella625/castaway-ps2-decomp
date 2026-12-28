#include "common/StringFunctions.h"
#include "engine/effects/EffectsManager.h"
#include "game/simulator/core/SoundPlayer.h"
#include "weather/WeatherManager.h"

// WeatherManager's thunder is on its own here because SoundPlayer.h and EEngine.h both declare
// the clock classes.

// A flash in a random direction, and thunder after up to 1.6 seconds: near below a second.
void WeatherManager::TriggerLightningEffect()
{
    if (mLevelFlags[5])
        return;
    mLightningLevel = Effects::Rand2f() * 0.5f + 0.5f;
    mLightningPitch = rand() % 31 - 64;
    mLightningYaw = rand() % 95;
    int delay = rand() % 2000 - 400;
    char name[0x40];
    if (delay < 1000)
        Sprintf(name, "thunder-near");
    else
        Sprintf(name, "thunder-far");
    const Weather::WeatherSounds *sounds =
        (const Weather::WeatherSounds *)mQuickdata->GetRow(mSoundsTable, name);
    u32 sound = sounds->mSounds[rand() % sounds->mSounds.size()];
    GetSoundPlayer()->PlayBySource(sound, 0, delay, false);
}
