#include "game/ui/core/CUnlockDisplay.h"

// A box with no width or height gets 0.01 of each.
void CUnlockDisplay::SetDisplayBox(f32 left, f32 top, f32 right, f32 bottom)
{
    mBoxLeft = left;
    mBoxTop = top;
    mBoxRight = right;
    mBoxBottom = bottom;
    if (right - left <= 0.0f)
        mBoxRight = mBoxLeft + 0.01f;
    if (bottom - top <= 0.0f)
        mBoxBottom = mBoxTop + 0.01f;
}

void CUnlockDisplay::ManualCameraPos(f32 x, f32 y, f32 z)
{
    mCameraPos.x = x;
    mCameraPos.y = y;
    mCameraPos.z = z;
}

// Lights past the fourth are ignored; setting one raises the count to include it.
void CUnlockDisplay::SetDirectLight(f32 r, f32 g, f32 b, int light)
{
    if (light < 4) {
        if (mLights.mNumDirectional < light + 1)
            mLights.mNumDirectional = light + 1;
        mLights.mDirectional[light].mColor = EVec3(r, g, b);
    }
}

void CUnlockDisplay::SetAmbientLight(f32 r, f32 g, f32 b)
{
    mLights.mAmbient = EVec3(r, g, b);
}

void CUnlockDisplay::SetMultiColorNumber(int number)
{
    for (CUnlockDisplayObject *object = mObjects; object; object = object->mNext)
        object->SetMultiColorIndex(number);
}
