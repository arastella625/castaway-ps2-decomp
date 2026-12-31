#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "engine/graphics/E3DWindow.h"

// How far a point is past a plane. A macro: an inline function taking the plane by reference keeps
// its address in a register, and the game reads each number off the window.
#define DISTANCE(point, plane)                                                                 \
    ((point).x * (plane).x + (point).y * (plane).y + (point).z * (plane).z + (plane).w)

// 1 when the sphere is outside the view: past a side plane, too near or too far.
bool E3DWindow::Test(const EBoundSphere &sphere)
{
    if (DISTANCE(sphere.mCenter, mFrustum[0]) > sphere.mRadius)
        return 1;
    if (DISTANCE(sphere.mCenter, mFrustum[1]) > sphere.mRadius)
        return 1;
    f32 depth = DISTANCE(sphere.mCenter, mFrustum[4]);
    if (depth < mNear - sphere.mRadius)
        return 1;
    if (DISTANCE(sphere.mCenter, mFrustum[3]) > sphere.mRadius)
        return 1;
    if (DISTANCE(sphere.mCenter, mFrustum[2]) > sphere.mRadius)
        return 1;
    if (depth > mFar + sphere.mRadius)
        return 1;
    return 0;
}

#define CORNER(box, offset) (*(const f32 *)((const u8 *)&(box) + (offset)))

// 1 when the box is outside the view. Otherwise 4 when it reaches behind the camera, with 2 when it is
// near enough to be cut by the near plane.
int E3DWindow::Test(const EBound3 &box)
{
    f32 x, y, z, a, b;
    x = CORNER(box, mCornerA[0][0]);
    y = CORNER(box, mCornerA[0][1]);
    z = CORNER(box, mCornerA[0][2]);
    a = x * mFrustum[0].x + y * mFrustum[0].y + z * mFrustum[0].z + mFrustum[0].w;
    x = CORNER(box, mCornerB[0][0]);
    y = CORNER(box, mCornerB[0][1]);
    z = CORNER(box, mCornerB[0][2]);
    b = x * mFrustum[0].x + y * mFrustum[0].y + z * mFrustum[0].z + mFrustum[0].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    x = CORNER(box, mCornerA[1][0]);
    y = CORNER(box, mCornerA[1][1]);
    z = CORNER(box, mCornerA[1][2]);
    a = x * mFrustum[1].x + y * mFrustum[1].y + z * mFrustum[1].z + mFrustum[1].w;
    x = CORNER(box, mCornerB[1][0]);
    y = CORNER(box, mCornerB[1][1]);
    z = CORNER(box, mCornerB[1][2]);
    b = x * mFrustum[1].x + y * mFrustum[1].y + z * mFrustum[1].z + mFrustum[1].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    f32 depthA, depthB;
    x = CORNER(box, mCornerA[4][0]);
    y = CORNER(box, mCornerA[4][1]);
    z = CORNER(box, mCornerA[4][2]);
    depthA = x * mFrustum[4].x + y * mFrustum[4].y + z * mFrustum[4].z + mFrustum[4].w;
    x = CORNER(box, mCornerB[4][0]);
    y = CORNER(box, mCornerB[4][1]);
    z = CORNER(box, mCornerB[4][2]);
    depthB = x * mFrustum[4].x + y * mFrustum[4].y + z * mFrustum[4].z + mFrustum[4].w;
    if (depthA < mNear && depthB < mNear)
        return 1;
    x = CORNER(box, mCornerA[3][0]);
    y = CORNER(box, mCornerA[3][1]);
    z = CORNER(box, mCornerA[3][2]);
    a = x * mFrustum[3].x + y * mFrustum[3].y + z * mFrustum[3].z + mFrustum[3].w;
    x = CORNER(box, mCornerB[3][0]);
    y = CORNER(box, mCornerB[3][1]);
    z = CORNER(box, mCornerB[3][2]);
    b = x * mFrustum[3].x + y * mFrustum[3].y + z * mFrustum[3].z + mFrustum[3].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    x = CORNER(box, mCornerA[2][0]);
    y = CORNER(box, mCornerA[2][1]);
    z = CORNER(box, mCornerA[2][2]);
    a = x * mFrustum[2].x + y * mFrustum[2].y + z * mFrustum[2].z + mFrustum[2].w;
    x = CORNER(box, mCornerB[2][0]);
    y = CORNER(box, mCornerB[2][1]);
    z = CORNER(box, mCornerB[2][2]);
    b = x * mFrustum[2].x + y * mFrustum[2].y + z * mFrustum[2].z + mFrustum[2].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    if (depthA > mFar && depthB > mFar)
        return 1;
    int result = 0;
    if (depthA <= 0.0f || depthB <= 0.0f)
        result = 4;
    if (depthA <= field_0x2f4 || depthB <= field_0x2f4)
        result |= 2;
    return result;
}

int E3DWindow::TestAsRect(const EBound3 &box)
{
    f32 x, y, a, b;
    x = CORNER(box, mCornerA[0][0]);
    y = CORNER(box, mCornerA[0][1]);
    a = x * mFrustum[0].x + y * mFrustum[0].y + mFrustum[0].w;
    x = CORNER(box, mCornerB[0][0]);
    y = CORNER(box, mCornerB[0][1]);
    b = x * mFrustum[0].x + y * mFrustum[0].y + mFrustum[0].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    x = CORNER(box, mCornerA[1][0]);
    y = CORNER(box, mCornerA[1][1]);
    a = x * mFrustum[1].x + y * mFrustum[1].y + mFrustum[1].w;
    x = CORNER(box, mCornerB[1][0]);
    y = CORNER(box, mCornerB[1][1]);
    b = x * mFrustum[1].x + y * mFrustum[1].y + mFrustum[1].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    x = CORNER(box, mCornerA[3][0]);
    y = CORNER(box, mCornerA[3][1]);
    a = x * mFrustum[3].x + y * mFrustum[3].y + mFrustum[3].w;
    x = CORNER(box, mCornerB[3][0]);
    y = CORNER(box, mCornerB[3][1]);
    b = x * mFrustum[3].x + y * mFrustum[3].y + mFrustum[3].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    x = CORNER(box, mCornerA[2][0]);
    y = CORNER(box, mCornerA[2][1]);
    a = x * mFrustum[2].x + y * mFrustum[2].y + mFrustum[2].w;
    x = CORNER(box, mCornerB[2][0]);
    y = CORNER(box, mCornerB[2][1]);
    b = x * mFrustum[2].x + y * mFrustum[2].y + mFrustum[2].w;
    if (a > 0.0f && b > 0.0f)
        return 1;
    return 0;
}

static inline EVec3 Rotate(const EVec3 &v, const EMat4 &mat)
{
    EVec3 result(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2]);
    return result;
}

// The camera's place and the way it looks, down its own -z.
void E3DWindow::LookAtMatrixChanged()
{
    CalcLookAtDotProjection();
    mPosition = *(EVec3 *)mCamera.m[3];
    mDirection = Rotate(EVec3(0.0f, 0.0f, -1.0f), mCamera);
}
