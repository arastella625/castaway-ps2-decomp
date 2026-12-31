#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "common/EVec2.h"
#include "common/EVec3Length.h"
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

void Transform(EVec4 &result, const EMat4 &matrix, const EVec4 &v); // 0x3DB168

static inline EVec4 operator*(const EVec4 &v, const EMat4 &mat)
{
    EVec4 result;
    Transform(result, mat, v);
    return result;
}

int E3DWindow::TransformToScreen(const EVec3 &world, EVec2 &screen)
{
    EVec4 point = EVec4(world) * mLookAtProjection;
    if (point.w > 0.0f) {
        f32 scale = 1.0f / point.w;
        f32 *out = &screen.x;
        for (int i = 0; i < 2; i++)
            out[i] = point[i] * scale * mWindowViewport.mScale[i] + mWindowViewport.mOffset[i];
        return 1;
    }
    return 0;
}

int E3DWindow::TransformToScreen(const EVec3 &world, EVec3 &screen, f32 bias)
{
    EVec4 point = EVec4(world) * mLookAtProjection;
    if (point.w > 0.0f) {
        f32 scale = 1.0f / point.w;
        f32 *out = &screen.x;
        for (int i = 0; i < 2; i++)
            out[i] = point[i] * scale * mWindowViewport.mScale[i] + mWindowViewport.mOffset[i];
        screen.z = (point.z + bias) * scale * 0.5f + 0.5f;
        return 1;
    }
    return 0;
}

int E3DWindow::TransformToWorld(const EVec2 &screen, EVec3 &world)
{
    EVec2 point;
    point.x = (screen.x - mWindowViewport.mOffset.x) / mWindowViewport.mScale.x;
    point.y = (screen.y - mWindowViewport.mOffset.y) / mWindowViewport.mScale.y;
    if (point.x < -1.0f || point.x > 1.0f)
        return 0;
    if (point.y < -1.0f || point.y > 1.0f)
        return 0;
    f32 width, height;
    GetFOVLengths(&width, &height);
    world = mCamera[0] * (point.x * width) + mCamera[1] * (point.y * height) - mCamera[2];
    Normalize(world);
    return 1;
}

void E3DWindow::GetGroundPoint(EVec3 &result, const EVec3 &point, f32 z)
{
    EVec3 back;
    back = mPosition - point;
    Normalize(back);
    // Within 10 degrees of level, or looking up: only the direction counts.
    if (back.z < 0.1736f) {
        back.z = 0.0f;
        NormalizeXY(back);
        result = -back;
        result.z = z - 1.0f;
    } else {
        f32 distance = (z - mPosition.z) / back.z;
        result = mPosition + distance * back;
        result.z = z;
    }
}

void dummyTrace(const char *format, ...); // 0x402CF8  Wii's name

#ifdef NON_MATCHING
// Every instruction lines up (414 of 414) but for the registers: ours keeps the address of `corner`
// from its first use, one saved register more, and that shifts all the others. The game forms it at
// the first GetGroundPoint. Tried: one `corner`, one for each half and one for each block; a copy
// from a named vector; the first two corners as an inline function that fills or returns it.
void E3DWindow::Get3DQuadFromScreenTrapAtZ(f32 z, const f32 *trapezoid, EVec3 *quad)
{
    dummyTrace("Cam=");
    EVec2 screen;
    EVec3 point;
    f32 half = trapezoid[1] * 0.5f;
    screen.x = half + 0.5f;
    screen.y = trapezoid[0];
    TransformToWorld(screen, point);
    {
        EVec3 corner;
        EVec3 result(point.x * mCamera.m[0][0] + point.y * mCamera.m[1][0] + point.z * mCamera.m[2][0],
                     point.x * mCamera.m[0][1] + point.y * mCamera.m[1][1] + point.z * mCamera.m[2][1],
                     point.x * mCamera.m[0][2] + point.y * mCamera.m[1][2] + point.z * mCamera.m[2][2]);
        EVec3 local = result;
        point += mPosition;
        dummyTrace("UR=");
        EVec3 back;
        back = mPosition - point;
        back.z = 0.0f;
        EVec3 *v = &back;
        f32 length = MagXY(back);
        if (length != 0.0f)
            *v *= 1.0f / length;
        corner = -back;
        corner.z = z - 1.0f;
        quad[0] = corner;
    }
    screen.x = 0.5f - half;
    TransformToWorld(screen, point);
    {
        EVec3 corner;
    {
        EVec3 local = Rotate(point, mCamera);
        point += mPosition;
        dummyTrace("UL=");
    }
        EVec3 back;
        back = mPosition - point;
        back.z = 0.0f;
        EVec3 *v = &back;
        f32 length = MagXY(back);
        if (length != 0.0f)
            *v *= 1.0f / length;
        corner = -back;
        corner.z = z - 1.0f;
        quad[1] = corner;
    }
    EVec3 corner;
    half = trapezoid[3] * 0.5f;
    screen.x = 0.5f - half;
    screen.y = trapezoid[2];
    TransformToWorld(screen, point);
    {
        EVec3 local = Rotate(point, mCamera);
        point += mPosition;
        dummyTrace("LL=");
        GetGroundPoint(corner, point, z);
        quad[2] = corner;
    }
    screen.x = half + 0.5f;
    TransformToWorld(screen, point);
    {
        EVec3 local = Rotate(point, mCamera);
        point += mPosition;
        dummyTrace("LR=");
        GetGroundPoint(corner, point, z);
        quad[3] = corner;
    }
    dummyTrace("quad=");
}
#endif
