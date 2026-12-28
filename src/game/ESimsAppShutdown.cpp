#include "game/ESimsApp.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/EWindow.h"
#include "engine/manager/EShaderManager.h"
#include "game/level/ELevelManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/statemachine/EGameState.h"
#include "game/statemachine/StateMachine.h"

void ESimsApp::Shutdown()
{
    _globals.BeginSaveGame();
    globs->Shutdown();
    if (_quickdataman.GetCurrentLanguage() && _localizationShaders) {
        _shaderman.Free(_localizationShaders);
        _localizationShaders = 0;
        _localizationShadersCount = 0;
    }
    StateMachineManager::Shutdown();
    mGameStateMan->DeleteAllStates();
    delete mGameStateMan;
    mGameStateMan = 0;
    _globals.Reset();
    if (mWindow)
        delete mWindow;
    _levelman.EResourceManager::Shutdown();
}
