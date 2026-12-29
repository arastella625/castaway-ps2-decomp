#include "game/interactor/Physics.h"

Physics::Physics()
    : mPos(0.0f), mVelocity(0.0f), mAcceleration(0.0f), mDrag(0.0f), mMaxVelocity(0.0f)
{
    pad_0x2c = 0;
}

Physics::~Physics()
{
}
