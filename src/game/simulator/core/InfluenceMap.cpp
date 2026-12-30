#include "game/simulator/core/InfluenceMap.h"

InfluenceMap::InfluenceMap(int xSize, int ySize)
{
    mXSize = xSize;
    mYSize = ySize;
    mLists = new ObjectList[xSize * ySize];
}

InfluenceMap::~InfluenceMap()
{
    RemoveAll();
    delete[] mLists;
    mLists = 0;
}

void InfluenceMap::RemoveAll()
{
    for (int x = 0; x < mXSize; x++) {
        for (int y = 0; y < mYSize; y++)
            mLists[x * mYSize + y].RemoveAll();
    }
}

InfluenceMap::ObjectList *InfluenceMap::GetObjectList(int x, int y)
{
    if (x < 0 || y < 0 || x >= mXSize || y >= mYSize)
        return 0;
    return mLists[x * mYSize + y].GetItems();
}
