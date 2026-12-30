#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"

#pragma implementation "engine/manager/EControllerManager.h"

EControllerManager::EControllerManager()
{
    mPlayerMapped = false;
}

EControllerManager::~EControllerManager()
{
}

// The player starts on the first pad.
bool EControllerManager::Init()
{
    mPlayerIndex = 0;
    mPlayerMapped = true;
    return true;
}

void EControllerManager::Update()
{
    for (int i = 0; i < 2; i++)
        _ctrlPads[i]->Update();
}

void EControllerManager::Shutdown()
{
}

void EControllerManager::MapPlayerToController(u32 index)
{
    mPlayerIndex = index;
    mPlayerMapped = true;
}

void EControllerManager::UnmapPlayer()
{
    mPlayerMapped = false;
}

bool EControllerManager::GetPlayerMapped()
{
    return mPlayerMapped;
}

EController *EControllerManager::GetPlayerController()
{
    if (mPlayerIndex == -1)
        return 0;
    return _ctrlPads[mPlayerIndex];
}

int EControllerManager::FindActiveController()
{
    int found = -1;
    for (int i = 0; i < 2; i++) {
        if (_ctrlPads[i]->IsInUse()) {
            found = i;
            break;
        }
    }
    return found;
}

void EControllerManager::Flush()
{
    for (int i = 0; i < 2; i++)
        _ctrlPads[i]->Flush();
}

// Only the first pad gets the table, and the player has to be mapped again.
void EControllerManager::MapControllerCommands(EBtnToCmdAssoc *table, int count)
{
    _ctrlPads[0]->SetCommandMap(table, count);
    mPlayerMapped = false;
}

u32 EControllerManager::GetPlayerControllerIndex()
{
    return mPlayerIndex;
}

// Wii: out of range gives no controller.
EController *EControllerManager::GetController(int index)
{
    EController *pad = 0;
    if (index < 2) {
        pad = _ctrlPads[index];
    }
    return pad;
}
