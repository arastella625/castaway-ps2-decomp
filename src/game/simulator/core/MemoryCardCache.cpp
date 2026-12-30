#include "game/simulator/core/MemoryCardCache.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core2/TreeStack.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/Neighborhood.h"

// Frees the subsections and the buffer, and clears the flags.
void MemoryCardCache::Destroy()
{
    DestroySubsectionCache();
    if (mBuffer) {
        ResourceHeap()->Free(mBuffer);
        mBuffer = 0;
    }
    field_0x14 = false;
    mHasConfig = false;
    mInitialized = false;
}

// The name list has this address as GetConfig: that one is 0x207900, which reads the card.
int MemoryCardCache::PutConfig(const char *data, u32 size)
{
    if (!mInitialized) {
        mError = 1;
        return 0;
    }
    if (!mBuffer) {
        mBuffer = ResourceHeap()->MallocAlignedWrapper(0x2000, 0x40, 0, 0);
        if (!mBuffer) {
            mError = 2;
            return 0;
        }
    }
    memcpy(mBuffer, data, size);
    mHasConfig = true;
    return 1;
}

int MemoryCardCache::GetCurrentBuildVerNum(int a, int b, int c, int d)
{
    return (a << 24) | ((b & 0xff) << 16) | ((c & 0xff) << 8) | (d & 0xff);
}

int MemoryCardCache::LoadMemoryCardToCache(const MemoryDevicePort_t &port)
{
    return Globs::pNghResFile->GetMemoryCardCache()->LoadCacheFromMemoryCard(port, Globs::pNghResFile);
}

int MemoryCardCache::SaveMemoryCardCacheToCard(const MemoryDevicePort_t &port)
{
    return Globs::pNghResFile->GetMemoryCardCache()->SaveAllToMemoryCard(port);
}

u32 MemoryCardCache::GetTotalSaveGameSize()
{
    return Globs::pNghResFile->GetLayout()->GetTotalSize();
}

void MemoryCardCache::DestroySubsectionCache()
{
    if (mSubsections) {
        for (u32 i = 0; i < mLayout->GetSubSectionCnt(); i++) {
            if (mSubsections[i]) {
                MainHeap()->Free(mSubsections[i]);
                mSubsections[i] = 0;
            }
        }
        if (mSubsectionSizes) {
            MainHeap()->Free(mSubsectionSizes);
            mSubsectionSizes = 0;
        }
        MainHeap()->Free(mSubsections);
        mSubsections = 0;
    }
}

int MemoryCardCache::PutSection(const NghLayout *layout, const char *data, u32 offset, u32 size)
{
    if (!mInitialized || !mSubsections) {
        mError = 1;
        return 0;
    }
    u32 number = layout->GetSubSectionNumberForOffset(offset);
    u32 blockSize;
    switch (layout->GetSectionNumberForOffset(offset)) {
    case 0:
    case 1:
        blockSize = size;
        break;
    case 2:
        blockSize = layout->GetSectionTotalSize(2);
        break;
    case 3:
        blockSize = ((int)size + 0x1fff) & -0x2000;
        break;
    case 4:
        blockSize = size;
        break;
    case 5:
        blockSize = ((int)size + 0x1fff) & -0x2000;
        break;
    default:
        blockSize = size;
        break;
    }
    if (mSubsections[number] && mSubsectionSizes[number] != blockSize) {
        MainHeap()->Free(mSubsections[number]);
        mSubsections[number] = 0;
        mSubsectionSizes[number] = 0;
    }
    if (!mSubsections[number]) {
        mSubsections[number] = MainHeap()->MallocAlignedWrapper(blockSize, 0x40, 0, 0);
        mSubsectionSizes[number] = blockSize;
    }
    if (!mSubsections[number]) {
        mSubsectionSizes[number] = 0;
        mError = 2;
        return 0;
    }
    memcpy(mSubsections[number], data, size);
    field_0x14 = true;
    return 1;
}
