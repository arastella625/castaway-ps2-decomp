#include "game/simulator/core2/RelMatrixImpl.h"

int RelMatrixImpl::Init()
{
    return 1;
}

int RelMatrixImpl::CountKeys()
{
    return mArrays.size();
}

int RelMatrixImpl::GetNthKey(int n)
{
    if (n >= 0 && (u32)n < mArrays.size())
        return mArrays[n]->mKey;
    return 0;
}

RelArray **RelMatrixImpl::FindArray(int key)
{
    RelArray **it = mArrays.begin();
    while (it != mArrays.end() && (*it)->mKey != key)
        ++it;
    return it;
}

int RelMatrixImpl::GetArraySize(int key)
{
    RelArray **it = FindArray(key);
    if (it != mArrays.end())
        return (*it)->mValues.size();
    return 0;
}

// BUG: no test for a missing key: it reads the array pointer one past the end.
int RelMatrixImpl::GetValue(int key, int index)
{
    return (*FindArrayInline(key))->mValues[index];
}
