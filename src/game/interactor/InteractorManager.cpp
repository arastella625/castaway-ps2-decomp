#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"

int InteractorModule::ClearCameraFilter(int player)
{
    return ClearCameraFilterInline(player);
}

InteractorModule::InteractorInputManager *InteractorModule::InteractorManager::GetInputManagerOutOfLine()
{
    return s_pInputManager;
}

InteractorModule::InteractorVisualizer *InteractorModule::InteractorManager::GetVisualizerOutOfLine()
{
    return s_pVisualizer;
}

// Wii: DestroyResources(FloorPainter &), out of line here, next to the manager's getters.
void InteractorModule::InteractorVisualizer::DestroyResources(FloorPainter &p)
{
    DestroyResourceSet(p);
}

// Wii: each vector gets a named allocator, a temporary that takes 16 bytes of the frame.
InteractorModule::InteractorManager::InteractorManager()
    : field_0x0(0),
      mInteractors(eastl::allocator("InteractorManager")),
      mActive(eastl::allocator("InteractorManager")),
      mPending(eastl::allocator("InteractorManager")),
      field_0x3c(0),
      mInfos(eastl::allocator("InteractorManager"))
{
}

InteractorModule::InteractorManager *InteractorModule::InteractorManager::GetSingleton()
{
    if (!s_pInteractorManager)
        s_pInteractorManager = new InteractorManager;
    return s_pInteractorManager;
}

InteractorModule::Interactor *InteractorModule::InteractorManager::GetPlayerInteractor(int id, int type)
{
    if (IsValidPlayerId(id)) {
        ActiveInteractor &active = mActive[id];
        if (type == -1 || active.mType == type)
            return active.mInteractor;
    }
    return 0;
}

// An id that is not valid reads player 0's info.
const InteractorModule::InteractorInfo &InteractorModule::InteractorManager::GetPlayerInteractorInfo(int id) const
{
    if (!IsValidPlayerId(id))
        id = 0;
    return mInfos.mpBegin[id];
}
