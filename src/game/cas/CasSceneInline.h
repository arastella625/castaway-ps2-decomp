#ifndef GAME_CAS_CASSCENEINLINE_H
#define GAME_CAS_CASSCENEINLINE_H

#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EMirrorPortal.h"
#include "game/cas/CasScene.h"
#include "game/cas/ReleaseMacros.h"
#include "game/level/EResource.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "weather/WeatherManager.h"

// The scenes' destructors contain CasScene's and CasListener's.
inline CasListener::~CasListener()
{
}

#ifndef CASSCENE_DESTRUCTOR_OUT_OF_LINE // CasScene.cpp has the copy at 0x143738
inline
#endif
CasScene::~CasScene()
{
    RELEASE_RESOURCE(mLevel);
    delete mWindow;
    mWindow = 0;
    if (mAmbientScore) {
        mAmbientScore->Stop();
        delete mAmbientScore;
        mAmbientScore = 0;
    }
    GetWeatherManager()->Suspend();
}

#endif
