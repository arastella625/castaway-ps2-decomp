#include "common/EBound3.h"
#include "engine/graphics/ECullPlane.h"

void ECullPlane::SetPlane(const EVec4 &plane)
{
    EBound3 box(0.0f); // only its addresses are used
    mPlane = plane;
    const f32 *base = &box.mMin.x;
    const f32 *low = &box.mMin.x;
    const f32 *high = &box.mMax.x;
    for (int i = 0; i < 3; i++) {
        if ((&mPlane.x)[i] > 0.0f) {
            mNear[i] = &high[i] - base;
            mFar[i] = &low[i] - base;
        } else {
            mNear[i] = &low[i] - base;
            mFar[i] = &high[i] - base;
        }
    }
}
