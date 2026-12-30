#define CTILEPT_DECLARE_ONLY
#include "common/EGlobal.h"
#include "game/EIWallPart.h"
#include "game/ERoomWall.h"
#include "game/interactor/CameraManager.h"

// Wii: GetVisible, whether the part is drawn in that view (instance flags 1 and 2).
int EIWallPart::GetVisible(int context) const
{
    if (context == 0)
        return mInstanceFlags & 1;
    if (context == 1)
        return ((int)mInstanceFlags >> 1) & 1;
    return 0;
}

// The square of the distance from the camera to the nearest part that is drawn.
f32 ERoomWall::CalShortDistToCam(int context)
{
    mShortDist[context] = 10000.0f;
    NLIteratorPtrType *node = mParts.Head();
    if (!node)
        return mShortDist[context];
    bool first = true;
    EVec3 eye = _globals.mCam->mEye;
    while (node) {
        EIWallPart *part = mParts.GetValue(node);
        if (part->GetVisible(context)) {
            EMat4 orient(part->mOrient);
            const EVec3 &pos = *(EVec3 *)orient.m[3];
            EVec3 diff = eye - pos;
            f32 dist = diff.MagSq();
            if (first) {
                mShortDist[context] = dist;
                first = false;
            } else if (dist < mShortDist[context]) {
                mShortDist[context] = dist;
            }
        }
        node = node->mNext;
    }
    return mShortDist[context];
}
