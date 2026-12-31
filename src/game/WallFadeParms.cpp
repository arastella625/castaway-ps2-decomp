#include "game/ERoom.h"

void WallFadeParms::Validate()
{
    if (field_0x18 < mNear)
        field_0x1c = mNear;
    if (mFar < mNear)
        mFar = mNear;
    mRange = mFar - mNear;
    mInvRange = 1.0f / mRange;
}
