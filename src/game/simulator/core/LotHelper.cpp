#include "game/simulator/core/LotHelper.h"

#include "engine/manager/EDatasetManager.h"

// An insertion sort over the whole list, the sorted part included.
void LotHelper::FinalizeQueuedResFileAdds()
{
    if (mQueuedCount > 0) {
        mCount += mQueuedCount;
        int count = mCount;
        for (int i = 1; i < count; i++) {
            u32 guid = mGuids[i];
            u32 lots = mLots[i];
            int j = i;
            int k = i - 1;
            while (j > 0 && guid < mGuids[k]) {
                mGuids[j] = mGuids[k];
                mLots[j] = mLots[k];
                j--;
                k--;
            }
            mGuids[j] = guid;
            mLots[j] = lots;
        }
        mQueuedCount = 0;
    }
}

int LotHelper::findResFileObjectIndex(u32 guid)
{
    int low = 0;
    int high = mCount - 1;
    while (low <= high) {
        int middle = (high - low) / 2 + low;
        if (mGuids[middle] == guid)
            return middle;
        if (mGuids[middle] < guid)
            low = middle + 1;
        else
            high = middle - 1;
    }
    for (int i = 0; i < mQueuedCount; i++) {
        if (mGuids[i + mCount] == guid)
            return i + mCount;
    }
    mGuids[mCount + mQueuedCount] = guid;
    mLots[mCount + mQueuedCount] = 0;
    mQueuedCount++;
    return mCount + mQueuedCount - 1;
}

void LotHelper::FlagDatasetForLot(u32 guid, int lot, bool used)
{
    int index = findResFileObjectIndex(guid);
    if (used)
        mLots[index] |= 1 << (lot - 1);
    else
        mLots[index] &= ~(1 << (lot - 1));
}

void LotHelper::ResetFlagsForLot(int lot)
{
    for (int i = 0; i < mCount; i++)
        mLots[i] &= ~(1 << (lot - 1));
}

// Both go through all 1,024 entries, used or not.
void LotHelper::AddRefObjectsInLot(int lot)
{
    for (int i = 0; i < 1024; i++) {
        if (mLots[i] & (1 << (lot - 1)))
            _datasetman.EResourceManager::AddRefAsync(mGuids[i]);
    }
}

void LotHelper::DelRefObjectsInLot(int lot)
{
    for (int i = 0; i < 1024; i++) {
        if (mLots[i] & (1 << (lot - 1)))
            _datasetman.EResourceManager::DelRef(mGuids[i], 1);
    }
}
