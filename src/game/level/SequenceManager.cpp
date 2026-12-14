#include "game/level/SequenceManager.h"
#include "common/EGlobal.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/GameData.h"

// Wii's GetSingleton tests new's result before constructing; this compiler does not.
SequenceManager *SequenceManager::GetSingleton()
{
    if (!s_pSequenceManager)
        s_pSequenceManager = new SequenceManager;
    return s_pSequenceManager;
}

// Wii: if (mSequenceType == 0) around the whole body; field_0x4 gets a float constant there.
void SequenceManager::StartSequence(eSequenceType type)
{
    if (mSequenceType != 0)
        return;
    if (mButtonFilter == 0) {
        if (_globals.mScreenManager)
            _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4B);
        mButtonFilter = _pCtrlMan->GetController(0)->AddFilter(0xFFFFFFFF, "SequenceMgr", 100);
        if (_gd.mHud && _gd.mHud->mActionMenu)
            _gd.mHud->mActionMenu->CloseMenu(false);
    }
    H2DTarget::IncPause(true);
    GetNeighborhood()->GetSimCache()->ForceFillSimCache();
    ReleaseAllBackgroundModels();
    mRenderManager.AddAllCachedSimsForRendering();
    mSequenceType = type;
    field_0x4 = 0.0f;
    field_0x8 = 0;
    field_0xc = 0;
    LoadBackgroundModel(1);
    mFader.FadeActivate();
    if (mSequenceType == 2)
        LoadCatamaranModel();
    LoadAllCommonModels();
    mRenderManager.TurnOffAllSims();
}

// Screen 0x4B is the credits' Flash screen; tree return code 1 and flow state 1 are the
// Wii's arguments.
void SequenceManager::EndCredits()
{
    H2DTarget::ReleasePause(true);
    if (mButtonFilter) {
        if (_globals.mScreenManager)
            _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4B);
        _pCtrlMan->GetController(0)->RemoveFilter(mButtonFilter);
        mButtonFilter = 0;
    }
    cXObject::overrideDialogReturnCode = 1;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
}

// Wii: (cache + 1) & 1, between the two caches.
void SequenceManager::SwapBackgroundCache()
{
    mBackgroundCache = (mBackgroundCache + 1) & 1;
}
