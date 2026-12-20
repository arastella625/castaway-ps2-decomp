#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"
#include "game/interactor/DirectInteractor.h"
#include "common/EGlobal.h"

int InteractorModule::SetCameraFilter(int player)
{
    return SetCameraFilterInline(player);
}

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

// Wii: the DirectInteractor overloads keep no resources of their own.
int InteractorModule::InteractorVisualizer::CreateResources(DirectInteractor &d)
{
    return 1;
}

int InteractorModule::InteractorVisualizer::DestroyResources(DirectInteractor &d)
{
    return 1;
}

// The same body SimInteractor::PreDraw inlines: the player's draw entry gets the player and
// the cursor position, then goes into the house's draw table.
void InteractorModule::InteractorVisualizer::PreDraw(DirectInteractor &d)
{
    mOrderData[d.GetPlayerId()]->mPlayer = d.GetPlayerId();
    mOrderData[d.GetPlayerId()]->mPos = d.GetPos();
    _globals.mHouse->InsertHouseObject(mOrderData[d.GetPlayerId()]);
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

void InteractorModule::InteractorManager::Shutdown()
{
    if (field_0x0) {
        DestroyPlayerInteractorSets();
        s_pVisualizer->Shutdown();
        delete s_pVisualizer;
        s_pVisualizer = 0;
        delete s_pInputManager;
        s_pInputManager = 0;
        field_0x0 = 0;
    }
}

void InteractorModule::InteractorManager::Update(f32 seconds)
{
    if (field_0x0) {
        InteractorInputManager *input = s_pInputManager;
        for (int i = 0; i < input->mCount; i++)
            input->mInstances[i].Update(seconds);
        UpdateActivePlayerInteractors(seconds);
    }
}

int InteractorModule::InteractorManager::IsInitialized()
{
    return field_0x0;
}

// The type of the player's interactor, or -1.
int InteractorModule::InteractorManager::GetPlayerInteractorType(int id)
{
    if (!IsValidPlayerId(id))
        return -1;
    return mActive[id].mType;
}

// ChangeActiveInteractor with no interactor: type -1 and no params, at the next update.
bool InteractorModule::InteractorManager::ChangeActiveInteractorToNull(int id)
{
    if (!IsValidPlayerId(id))
        return false;
    u8 mask = 1 << id;
    if (field_0x3c & mask)
        return false;
    field_0x3c |= mask;
    mPending[id] = PendingInteractor(-1, 0);
    return true;
}
