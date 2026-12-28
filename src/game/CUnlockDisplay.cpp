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

// Waits for every object to be ready, starts them together and watches for the end.
void CUnlockDisplay::Update()
{
    if (!mSkipObjects) {
        CUnlockDisplayObject *object = mObjects;
        while (object) {
            CUnlockDisplayObject *next = object->mNext;
            object->Update();
            object = next;
        }
    }
    switch (mState) {
    case 0:
        if (mSetUp)
            mState = 1;
        break;
    case 1:
        mState = 2;
        // fall through
    case 2: {
        CUnlockDisplayObject *object = mObjects;
        bool ready = true;
        while (object && ready) {
            CUnlockDisplayObject *next = object->mNext;
            if (!object->IsReady())
                ready = false;
            else if (object->GetRadius() > mRadius)
                mRadius = object->GetRadius();
            object = next;
        }
        if (!ready)
            break;
        mState = 3;
        // fall through
    }
    case 3: {
        CUnlockDisplayObject *object = mObjects;
        while (object) {
            CUnlockDisplayObject *next = object->mNext;
            object->SetTrigger();
            object = next;
        }
        mRunning = 1;
        mState = 4;
        // fall through
    }
    case 4: {
        bool done = true;
        CUnlockDisplayObject *object = mObjects;
        mAllDone = 1;
        while (object && done) {
            CUnlockDisplayObject *next = object->mNext;
            if (!object->IsDone())
                done = false;
            if (!object->IsActive() || !object->IsReady())
                mAllDone = 0;
            object = next;
        }
        break;
    }
    case 5:
        mFinished = 1;
        mRunning = 0;
        break;
    }
}
