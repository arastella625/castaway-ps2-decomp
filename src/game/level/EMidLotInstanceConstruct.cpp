#include "game/level/EMidLotInstance.h"

// mAnim stands in for the animation controller, so its constructor is called by hand.
inline EMidLotInstance::AnimData::AnimData()
{
    new ((void *)this) EAnimController;
}

EMidLotInstance::EMidLotInstance(MidLotObject *object, eMidLotObjectType type)
    : mInstanceFlags(0), mObject(object), mObjectType(type), mObjectSubType(0), mObjectNumber(0),
      mMatsInDLs(0), mBounds(0.0f), mLevel(0), mLastNoteTime(0), mAnimationFrozen(0)
{
}
