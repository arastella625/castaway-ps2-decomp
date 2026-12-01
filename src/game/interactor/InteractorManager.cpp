#include "game/interactor/InteractorManager.h"

// An id that is not valid reads player 0's info.
const InteractorModule::InteractorInfo &InteractorModule::InteractorManager::GetPlayerInteractorInfo(int id) const
{
    if (!IsValidPlayerId(id))
        id = 0;
    return mInfos.mpBegin[id];
}
