#include "game/level/EMidLotInstance.h"

const EBound3 *EMidLotInstance::GetBounds() const
{
    return &mBounds;
}

void EMidLotInstance::GetBoundSphere(EBoundSphere &sphere)
{
    sphere = mBoundSphere;
}

void *EMidLotInstance::GetInstanceData()
{
    return &mBoundSphere;
}

int EMidLotInstance::GetInstanceFlags()
{
    return mInstanceFlags;
}

void EMidLotInstance::FreezeAnimation()
{
    mAnimationFrozen = 1;
}

void BranchInstance::SetLevel(ERLevel *level)
{
    mLevel = level;
}

f32 TreeInstance::GetLength() const
{
    return mObject->mLength;
}

f32 TreeInstance::GetArea() const
{
    return mObject->mWidth * mObject->mDepth;
}
