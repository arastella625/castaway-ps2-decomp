#include "game/ui/targets/tsc5/LoadGameTarget.h"
#include "engine/core/Background.h"
#include "game/BG.h"
#include "game/GameData.h"
#include "game/simulator/core/MemoryCardCache.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/ui/core/OptionsRecon.h"

void LoadGameTarget::BGCall_PerformLoad()
{
    BG::s_bBGComplete = false;
    _pBackground->ExecuteArgRoutine(BGExec_PerformLoad, this);
}

// Runs on the background thread.
void LoadGameTarget::BGExec_PerformLoad(void *target)
{
    LoadGameTarget *self = (LoadGameTarget *)target;
    if (self)
        self->PerformLoad();
    BG::End();
}

// Loads the neighbourhood from the port; with bit 1 of the flags and no neighbourhood file
// loaded, also the memory card cache and the options.
bool LoadGameTarget::PerformLoad()
{
    // One variable for the 1 and the results: the game keeps both in one register.
    int result = 1;
    mLoaded = result;
    NghResFile file;
    NghResFile::ResetChecksums();
    NghResFile *loaded = 0;
    result = SimsMemCardWrap::LoadGame(mPort);
    if (result != 1) {
        Globs::pNghResFile->FlushAllData();
    } else {
        _gd.LoadSavedNeighborhood();
        loaded = Globs::pNghResFile;
    }
    if (result != 1) {
        mLoaded = false;
    } else if ((mFlags & 2) && loaded == 0) {
        file.SetStoreChecksum(false);
        result = file.GetMemoryCardCache()->LoadCacheFromMemoryCard(mPort, &file);
        if (result != 1) {
            mLoaded = false;
        } else {
            OptionsRecon options;
            if (options.ReadIn(mPort) != 1)
                mLoaded = false;
            else if (file.LoadFromMemoryCardCache() != 1)
                mLoaded = false;
        }
    }
    return mLoaded;
}
