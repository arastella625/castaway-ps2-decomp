#include "game/ESimsDataManager.h"

// How much of the preload is done, from 0 to 1; -1 while there is none.
f32 ESimsDataManager::GetLoadProgress()
{
    if (mLoading != kPreloading)
        return -1.0f;
    if (!mLoadTotal)
        return 0.0f;
    return (f32)mLoadCount / (f32)mLoadTotal;
}
