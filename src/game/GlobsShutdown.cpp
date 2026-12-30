#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "weather/WeatherManager.h"

inline void cSoundPlayer::Shutdown()
{
    if (mEnabled && mInitialized) {
        mInitialized = false;
        if (g_pBoxX) {
            g_pBoxX->Shutdown();
            delete g_pBoxX;
            g_pBoxX = 0;
        }
    }
}

inline cSoundPlayer::~cSoundPlayer()
{
    if (mEnabled) {
        delete mSndSys;
        g_pSndSys = 0;
        mSndSys = 0;
    }
}

void Globs::Shutdown()
{
    if (pSound) {
        pSound->Shutdown();
        delete pSound;
        pSound = 0;
    }
    delete pHouse;
    pHouse = 0;
    delete pNeighborhood;
    pNeighborhood = 0;
    delete pNghResFile;
    pNghResFile = 0;
    delete pWeatherManager;
    pWeatherManager = 0;
    delete gObjectFolder;
    gObjectFolder = 0;
}
