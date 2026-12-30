#include "game/simulator/core/NghResFile.h"

#include "common/EGlobal.h"
#include "game/simulator/core/NghResFileInline.h"

void NghResFile::Init()
{
    int i;
    s_nNumThumbnails = mLayout->mNumThumbnails;
    sNumHouses = mLayout->mNumHouses;
    s_nNumModifiableFamilies = mLayout->mNumModifiableFamilies;
    s_nNumSimsPerFamily = mLayout->mNumSimsPerFamily;
    mNghLists = new NghResNode *[4];
    for (i = 0; i < 4; i++)
        mNghLists[i] = 0;
    mHouseLists = new NghResNode **[sNumHouses];
    for (i = 0; i < (int)sNumHouses; i++) {
        mHouseLists[i] = new NghResNode *[6];
        for (int j = 0; j < 6; j++)
            mHouseLists[i][j] = 0;
    }
    mUserLists = new NghResNode *[2];
    for (i = 0; i < 2; i++)
        mUserLists[i] = 0;
    mRegistry.clear();
    mThumbnails = new u32[s_nNumThumbnails];
    for (i = 0; i < s_nNumThumbnails; i++)
        mThumbnails[i] = 0;
}

// While _globals+0x4b8 is 1 the save's own copy stays: only the lists are emptied.
void NghResFile::FlushAllData()
{
    if (_globals.field_0x4b8 == 1) {
        FlushCharacterDataInline(true);
        FlushNeighborDataInline();
    } else {
        FlushSection(0);
        FlushSection(1);
        FlushSection(2);
        FlushSection(3);
        mCache->DestroyInline();
        FlushAllHouseContents();
        FlushCharacterDataInline(true);
        FlushNeighborDataInline();
    }
}

void NghResFile::SetLayout(NghLayout *layout)
{
    if (!layout || mLayout == layout)
        return;
    u32 thumbnails = layout->mNumThumbnails;
    u32 oldHouses = mLayout->mNumHouses;
    u32 houses = layout->mNumHouses;
    GetMemoryCardCache()->DestroyInline();
    mCache->Init(layout);
    delete[] mThumbnails;
    mThumbnails = new u32[thumbnails];
    for (u32 i = 0; i < thumbnails; i++)
        mThumbnails[i] = 0;
    for (u32 i = 0; i < oldHouses; i++)
        delete[] mHouseLists[i];
    delete[] mHouseLists;
    mHouseLists = new NghResNode **[houses];
    for (u32 i = 0; i < houses; i++) {
        mHouseLists[i] = new NghResNode *[6];
        for (int j = 0; j < 6; j++)
            mHouseLists[i][j] = 0;
    }
    mLayout = layout;
    s_nNumThumbnails = layout->mNumThumbnails;
    sNumHouses = mLayout->mNumHouses;
    s_nNumModifiableFamilies = mLayout->mNumModifiableFamilies;
    s_nNumSimsPerFamily = mLayout->mNumSimsPerFamily;
    if (GetCurrentHouse() > sNumHouses)
        SetCurrentHouseInline(1);
}
