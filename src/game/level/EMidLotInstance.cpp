#include "game/level/EMidLotInstance.h"
#include "game/level/EIStaticModel.h"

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

void EIStaticModel::ModifyColor(u32 color)
{
    mModifiableColor = color;
}

u32 EIStaticModel::GetModifiableColor()
{
    return mModifiableColor;
}
