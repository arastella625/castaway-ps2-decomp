// EGlobal's members and the free helpers beside them in the Wii's game/unity. The class is
// declared in common/EGlobal.h.
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/manager/EDatasetManager.h"
#include "game/simulator/core/Lot.h"

int GetSimulatorFunds()
{
    if (GetSimulator() == 0)
        return 0;
    return GetSimulator()->GetFunds();
}

bool SetSimulatorFunds(int funds)
{
    if (GetSimulator() == 0)
        return false;
    GetSimulator()->SetFunds(funds);
    return true;
}

int GetSimPetPoints()
{
    return 0;
}

void LoadHousePreloadDataset(int lot, char *suffix)
{
    char name[0x40];
    Sprintf(name, "lot_%02d%s", lot, suffix);
    _datasetman.AddRefAsync(name);
    EResourceManager::CalcId(name, true);
}
