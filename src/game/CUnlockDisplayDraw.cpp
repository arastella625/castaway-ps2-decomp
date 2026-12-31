#include "common/EVec3Length.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "game/ui/core/CUnlockDisplay.h"

extern "C" void *memset(void *block, int value, unsigned int size);
extern "C" f32 sinf(f32 x); // 0x35D7F0

// Wii: ANGLE_DTOR; the constant is one step above pi / 180, as in WindTree.cpp.
static inline f32 ANGLE_DTOR(f32 degrees)
{
    return degrees * 0.0174532942f;
}

// Wii: Normalize__5EVec3Fv returns the vector, which the caller goes on with. Const, so that it takes
// a temporary, as the Wii's member function does.
static inline const EVec3 &Normalized(const EVec3 &v)
{
    Normalize((EVec3 &)v);
    return v;
}

// How far back a view of half the angle has to be to hold a circle: the radius itself, and the side
// that the law of sines gives. The sines are arguments because PS2 calls sinf twice and only then
// reads the radius. Name ours.
static inline f32 FitDistance(f32 sinOther, f32 sinHalf, f32 radius)
{
    return radius * sinOther / sinHalf + radius;
}

// A box near the edges of the screen, a grey ambient light and three directional ones.
CUnlockDisplay::CUnlockDisplay()
{
    mState = 0;
    mBoxLeft = 192.0f / _pGfx->mActualScreenXSize;
    mBoxTop = 77.0f / _pGfx->mActualScreenYSize;
    mBoxRight = (_pGfx->mActualScreenXSize - 66.0f) / _pGfx->mActualScreenXSize;
    mBoxBottom = (_pGfx->mActualScreenYSize - 102.0f) / _pGfx->mActualScreenYSize;
    mRadius = 0.0f;
    mObjects = 0;
    mSetUp = 0;
    field_0x490 = 0;
    field_0x494 = 0;
    memset(&mLights, 0, sizeof(ELights));
    SetAmbientLight(0.3f, 0.3f, 0.3f);
    SetDirectLight(0.95f, 0.847f, 0.712f, 0);
    SetDirectLightDir(EVec3(1.0f, 0.0f, -1.0f), false, 0);
    SetDirectLight(0.618f, 0.618f, 0.786f, 1);
    SetDirectLightDir(EVec3(0.0f, 1.0f, 1.0f), false, 1);
    SetDirectLight(0.843f, 0.843f, 0.999f, 2);
    SetDirectLightDir(EVec3(-1.0f, 0.0f, -0.5f), false, 2);
    mAllDone = 0;
    mRunning = 0;
    mFinished = 0;
    mSkipObjects = 0;
    mCameraScale = 1.0f;
    ManualCameraPos(-0.25f, -0.25f, 0.125f);
}

// The camera looks at the middle of the objects from far enough away to see all of them, along
// mCameraPos turned with the first object. The directional lights turn with it too.
void CUnlockDisplay::Draw(ERC *rc)
{
    EVec3 v;
    EMat4 mat;
    if (!mRunning)
        return;
    if (mSkipObjects)
        return;
    if (mFinished)
        return;
    E3DWindow &view = mWindow;
    EVec3 eye, at, up;
    if (mSetUp != 1) {
        view.SetProjection(55.0f * _pGfx->mActualScreenYSize / _pGfx->mActualScreenXSize,
                              _pGfx->GetScreenAspect(), 0.2f, 4.0f);
        up = EVec3(0.0f, 0.0f, 1.0f);
        at = EVec3(0.0f, 0.0f, 1.64f);
        eye = at;
        eye.y += 1.205f;
        view.SetLookAt(eye, at, up);
    } else {
        f32 fieldOfView = 55.0f;
        up = EVec3(0.0f);
        up.z = 1.0f;
        CUnlockDisplayObject *object = mObjects;
        int count = 0;
        at = EVec3(0.0f);
        while (object) {
            at += object->GetCenter();
            object = object->mNext;
            count++;
        }
        at *= 1.0f / count;
        object = mObjects;
        if (object->mNext) {
            while (object) {
                if (Mag(object->GetCenter() - at) + object->GetRadius() > mRadius)
                    mRadius = 0.925f * (Mag(object->GetCenter() - at) + object->GetRadius());
                object = object->mNext;
            }
        }
        v = mObjects->GetRot();
        mat.RotateX(v.x);
        mat.PostRotateY(v.y);
        mat.PostRotateZ(v.z);
        v = mCameraPos;
        v = mat.VectorRotate(v);
        eye = at + mRadius * v;
        eye = at
            + Normalized(eye - at)
                * (FitDistance(sinf(ANGLE_DTOR(90.0f) - ANGLE_DTOR(fieldOfView * 0.5f)),
                               sinf(ANGLE_DTOR(fieldOfView * 0.5f)), mRadius)
                   * 1.05f / mCameraScale);
        eye -= mObjects->GetPos();
        view.SetLookAt(eye, at, up);
        f32 farPlane = Mag(at - eye) + mObjects->GetRadius() * 1.1f;
        f32 nearPlane = Mag(at - eye) - mObjects->GetRadius() * 1.1f;
        if (nearPlane < 0.0f)
            nearPlane = 0.0f;
        if (farPlane <= nearPlane)
            farPlane = nearPlane + 0.01f;
        view.SetProjection(fieldOfView * _pGfx->mActualScreenYSize / _pGfx->mActualScreenXSize,
                              (mBoxRight - mBoxLeft) * _pGfx->mActualScreenXSize
                                  / ((mBoxBottom - mBoxTop) * _pGfx->mActualScreenYSize),
                              nearPlane, farPlane);
    }
    view.SetViewport(TRect<f32>(mBoxLeft, mBoxTop, mBoxRight, mBoxBottom));
    EWindow *window = EWindow::m_pCurrentWindow;
    EWindow *window3D = EWindow::m_pCurrent3DWindow;
    view.Select(rc);
    rc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    for (int i = 0; i < mLights.mNumDirectional; i++) {
        if (mDirectLightFlag[i]) {
            v = at - eye;
            mat.RotateX(mDirectLightDir[i].x);
            mat.PostRotateY(mDirectLightDir[i].y);
            mat.PostRotateZ(mDirectLightDir[i].z);
            v = mat.VectorRotate(v);
            mLights.mDirectional[i].mDirection = Normalized(v);
        } else {
            v = mObjects->GetRot();
            mat.RotateX(v.x);
            mat.PostRotateY(v.y);
            mat.PostRotateZ(v.z);
            v = mDirectLightDir[i];
            v = mat.VectorRotate(v);
            mLights.mDirectional[i].mDirection = Normalized(v);
        }
    }
    rc->Lights(&mLights);
    CUnlockDisplayObject *object = mObjects;
    while (object) {
        CUnlockDisplayObject *next = object->mNext;
        object->Draw(rc);
        object = next;
    }
    if (window3D)
        window3D->Select(rc);
    else if (window)
        window->Select(rc);
}

// Lights past the fourth are ignored, as in SetDirectLight. The flag makes Draw turn the light with
// the camera's direction.
void CUnlockDisplay::SetDirectLightDir(EVec3 dir, bool flag, int light)
{
    if (light < 4) {
        if (mLights.mNumDirectional < light + 1)
            mLights.mNumDirectional = light + 1;
        mDirectLightFlag[light] = flag;
        mDirectLightDir[light] = Normalized(dir);
    }
}
