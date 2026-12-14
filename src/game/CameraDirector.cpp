#include "game/CameraDirector.h"

// Wii: the camera follows the dummy's first point (or the default matrix), offset by mat (or
// the default matrix again). With neither, it lets go.
void CameraDirector::AttachDummy(ENDummy *dummy, EMat4 *mat)
{
    if (mMode == 2)
        return;
    if (!IsEnabled())
        return;
    if (!dummy && !mat) {
        mDummyMat = 0;
        mOffsetMat = 0;
        return;
    }
    if (dummy)
        mDummyMat = (EMat4 *)dummy->mPoints[0].mMat;
    else
        mDummyMat = (EMat4 *)mDefaultMat;
    if (mat)
        mOffsetMat = mat;
    else
        mOffsetMat = (EMat4 *)mDefaultMat;
    field_0x2c8 = 1;
    field_0x294 = 0.0f;
    field_0x258 = 0;
    DisableControls();
}

// Wii: stores 1 or 0 by a compare with 1.
void CameraDirector::ForceDisableHud(bool disable)
{
    if (disable == 1) {
        mForceDisableHud = 1;
    } else {
        mForceDisableHud = 0;
    }
}

bool CameraDirector::IsForceDisableHud() const
{
    return mForceDisableHud == 1;
}
