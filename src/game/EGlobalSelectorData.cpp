#include "common/EGlobal.h"
#include "base/core/EThreadMutex.h"
#include "engine/resource/EResourceLoader.h"
#include "game/ESimsDataManager.h"
#include "game/simulator/core/ObjSelector.h"

// The file the data manager's commands go through: the loader hands it back with the command's
// two words. Name ours.
extern EFile g_commandFile; // 0x514980

// Wii: both bodies are ESimsDataManager's functions of the same names; inlined on PS2.
void EGlobal::LoadSelectorData(ObjSelector *selector, bool a) const
{
    selector->mDataRequested = 1;
    if (_simsdataman.mLoading || selector->mDataLoaded != 1) {
        _simsdataman.incWorkQueued();
        _simsdataman.mLoading = ESimsDataManager::kWorking;
        _pResLoader->Load(&_simsdataman, 1, &g_commandFile, 0, (u32)selector, a);
    }
}

void EGlobal::UnloadSelectorData(ObjSelector *selector) const
{
    selector->mDataRequested = 0;
    if (_simsdataman.mLoading || selector->mDataLoaded) {
        if (_simsdataman.mSelector == selector)
            _pResLoader->FlushCommandQueue();
        _simsdataman.undoPreload(selector);
    }
}
