#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"

InteractorModule::InteractorVisualizer *InteractorModule::InteractorManager::GetVisualizerOutOfLine()
{
    return s_pVisualizer;
}

// Wii: DestroyResources(FloorPainter &), out of line here, next to the manager's getters.
void InteractorModule::InteractorVisualizer::DestroyResources(FloorPainter &p)
{
    DestroyResourceSet(p);
}

// An id that is not valid reads player 0's info.
const InteractorModule::InteractorInfo &InteractorModule::InteractorManager::GetPlayerInteractorInfo(int id) const
{
    if (!IsValidPlayerId(id))
        id = 0;
    return mInfos.mpBegin[id];
}
