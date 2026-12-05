#include "game/statemachine/NeighborhoodState.h"
#include "game/statemachine/UIObjectBase.h"
#include "engine/manager/EDatasetManager.h"

// The neighbourhood's dataset. EDatasetManager's AddRefAsync and DelRef by id only forward
// to EResourceManager's, and PS2 calls those directly.
static const u32 kNeighborhoodDataset = 0x776CDA75;

// Wii: StateMachineState::Startup first.
void NeighborhoodState::Startup()
{
    _datasetman.EResourceManager::AddRefAsync(kNeighborhoodDataset);
    field_0x78 = 0;
    field_0x7c = 1;
}

// Wii: StateMachineState::Shutdown last.
void NeighborhoodState::Shutdown()
{
    delete field_0x78;
    field_0x78 = 0;
    _datasetman.EResourceManager::DelRef(kNeighborhoodDataset, 1);
}

void NeighborhoodState::Reset()
{
}

void NeighborhoodState::Draw(ERC *a)
{
}
