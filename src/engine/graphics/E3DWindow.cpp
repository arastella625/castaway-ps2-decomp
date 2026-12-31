#define E3DWINDOW_DEFINES_DESTRUCTOR
#include "engine/graphics/E3DWindow.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3Length.h"
#include "common/EVecMath.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"

#pragma implementation "engine/graphics/E3DWindow.h"

// Wii: a row vector through a matrix.
void Transform(EVec4 &result, const EMat4 &mat, const EVec4 &v); // 0x3DB168
// Wii: inverts a square matrix in place, given its rows and their count.
bool MatrixInvert(f32 *const *rows, int size); // 0x3C8710

inline void EWindow::operator delete(void *block)
{
    MainHeap()->Free(block);
}

inline EWindow::~EWindow()
{
    if (m_pCurrentWindow == this)
        m_pCurrentWindow = 0;
    if (m_pCurrent3DWindow == this)
        m_pCurrent3DWindow = 0;
}

E3DWindow::E3DWindow()
{
    mProjection.Id();
    mLookAt.Id();
    mLookAtProjection.Id();
    mFrustumType = 1;
    mViewportRect = mInputCoords;
    mOutputViewport = mOutputCoords;
    mAspect = 1.0f;
    mFieldOfView = 0.0f;
}

// What the two orthographic projections do with their matrix. Name ours.
static inline void SetOrtho(E3DWindow *window, const EMat4 &projection, f32 left, f32 right, f32 bottom,
    f32 top, f32 nearPlane, f32 farPlane)
{
    window->mFieldOfView = 0.0f;
    window->mAspect = (right - left) / (bottom - top);
    window->mNear = nearPlane;
    window->field_0x2f4 = nearPlane;
    window->mFar = farPlane;
    window->mProjection = projection;
    window->ProjectionMatrixChanged();
    window->mUnitProjection = window->mProjection;
    window->mUnitProjection[0] *= 0.5f;
    window->mUnitProjection[1] *= -0.5f;
    EVec4 &offset = window->mUnitProjection[3];
    offset.x = offset.x * 0.5f + 0.5f;
    offset.y = offset.y * -0.5f + 0.5f;
}

// Parked: 34 of 168 words differ. The game keeps the vector's address across both steps and puts
// the second product where the vector was; ours gives it a slot of its own. The stack has one block
// for each step, as an inlined function's frame does: without the two helpers 142 to 174 words
// differ. Tried: temporaries, names in blocks, names for the whole function, one helper for both.
#ifdef NON_MATCHING
static inline void ScaleBefore(EMat4 &matrix, f32 x, f32 y, f32 z)
{
    EMat4 scale;
    EMat4 made;
    EVec3 size(x, y, z);
    scale = made.Scale(size);
    EMat4 result;
    result.Mult4x4(scale, matrix);
    matrix = result;
}

static inline void ScaleAfter(EMat4 &matrix, f32 x, f32 y, f32 z)
{
    EMat4 scale;
    EMat4 made;
    scale = made.Scale(EVec3(x, y, z));
    EMat4 result;
    result.Mult4x4(matrix, scale);
    matrix = result;
}

void E3DWindow::SetOrthoProjectionForUIHD(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane,
    f32 farPlane, f32 scaleX, f32 scaleY, f32 scaleZ, f32 stretchX, f32 stretchY)
{
    EMat4 projection;
    projection.Ortho(left, right, bottom, top, nearPlane, farPlane);
    ScaleBefore(projection, scaleX, scaleY, scaleZ);
    ScaleAfter(projection, stretchX, stretchY, 1.0f);
    SetOrtho(this, projection, left, right, bottom, top, nearPlane, farPlane);
}
#endif

void E3DWindow::SetOrthoProjection(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane)
{
    EMat4 projection;
    projection.Ortho(left, right, bottom, top, nearPlane, farPlane);
    SetOrtho(this, projection, left, right, bottom, top, nearPlane, farPlane);
}

// Wii: a vector through a matrix, without the translation. Name ours.
// Parked: ours is 1289 words long and the game's 1274, and 485 of them line up; the stack slots
// agree. Tried: the corner tables as arguments, by index and in a macro; the plane's distance in a
// variable and as an argument; the normal by value; three forms of the rotation.
#ifdef NON_MATCHING
static inline EVec3 Rotate(const EVec3 &v, const EMat4 &mat)
{
    EVec3 result(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2]);
    return EVec3(result.x, result.y, result.z);
}

// Stores one of the view's planes, and for each axis which side of a box lies furthest along it.
// Name ours.
static inline void SetPlane(E3DWindow *window, EVec4 &plane, u8 *cornerA, u8 *cornerB, const EVec3 &normal)
{
    plane = EVec4(normal.x, normal.y, normal.z,
                  -(normal.x * window->mPosition.x + normal.y * window->mPosition.y +
                    normal.z * window->mPosition.z));
    for (int axis = 0; axis < 3; axis++) {
        if ((&normal.x)[axis] >= 0.0f) {
            cornerA[axis] = axis * 4;
            cornerB[axis] = axis * 4 + sizeof(EVec3);
        } else {
            cornerA[axis] = axis * 4 + sizeof(EVec3);
            cornerB[axis] = axis * 4;
        }
    }
}

static inline EVec4 operator*(const EVec4 &v, const EMat4 &mat)
{
    EVec4 result;
    Transform(result, mat, v);
    return result;
}

void E3DWindow::CalcViewportStructures()
{
    _pGfx->ComputeViewport(mWindowViewport, mViewportRect);
    _pGfx->ComputeViewport(mViewport, mOutputViewport);
    f32 nearZ = _pGfx->GetNearZVal();
    EVec4 point;
    EVec3 offset(mWindowViewport.mOffset.x, mWindowViewport.mOffset.y, mWindowViewport.mOffset.z);
    EVec3 scale(1.0f / mWindowViewport.mScale.x, 1.0f / mWindowViewport.mScale.y,
                1.0f / mWindowViewport.mScale.z);
    point = EVec4((mClip.left - offset.x) * scale.x, (mClip.top - offset.y) * scale.y,
                  (nearZ - offset.z) * scale.z, 1.0f);
    mCorners[0] = point * mInverseProjection;
    point = EVec4((mClip.right - offset.x) * scale.x, (mClip.top - offset.y) * scale.y,
                  (nearZ - offset.z) * scale.z, 1.0f);
    mCorners[1] = point * mInverseProjection;
    point = EVec4((mClip.left - offset.x) * scale.x, (mClip.bottom - offset.y) * scale.y,
                  (nearZ - offset.z) * scale.z, 1.0f);
    mCorners[2] = point * mInverseProjection;
    point = EVec4((mClip.right - offset.x) * scale.x, (mClip.bottom - offset.y) * scale.y,
                  (nearZ - offset.z) * scale.z, 1.0f);
    mCorners[3] = point * mInverseProjection;
    EVec3 normal;
    if (mFrustumType != 2) {
        normal = Cross(mCorners[0], mCorners[2]);
        Normalize(normal);
        normal = Rotate(normal, mCamera);
        SetPlane(this, mFrustum[0], mCornerA[0], mCornerB[0], normal);
        normal = Cross(mCorners[2], mCorners[3]);
        Normalize(normal);
        normal = Rotate(normal, mCamera);
        SetPlane(this, mFrustum[3], mCornerA[3], mCornerB[3], normal);
    }
    if (mFrustumType != 3) {
        normal = Cross(mCorners[3], mCorners[1]);
        Normalize(normal);
        normal = Rotate(normal, mCamera);
        SetPlane(this, mFrustum[1], mCornerA[1], mCornerB[1], normal);
        normal = Cross(mCorners[1], mCorners[0]);
        Normalize(normal);
        normal = Rotate(normal, mCamera);
        SetPlane(this, mFrustum[2], mCornerA[2], mCornerB[2], normal);
    }
    normal = Rotate(EVec3(0.0f, 0.0f, -1.0f), mCamera);
    SetPlane(this, mFrustum[4], mCornerA[4], mCornerB[4], normal);
    switch (mFrustumType) {
    case 2:
        normal = Cross(mCorners[0], mCorners[3]);
        Normalize(normal);
        normal = Rotate(normal, mCamera);
        SetPlane(this, mFrustum[0], mCornerA[0], mCornerB[0], normal);
        SetPlane(this, mFrustum[3], mCornerA[3], mCornerB[3], normal);
        break;
    case 3:
        normal = Cross(mCorners[3], mCorners[0]);
        Normalize(normal);
        normal = Rotate(normal, mCamera);
        SetPlane(this, mFrustum[1], mCornerA[1], mCornerB[1], normal);
        SetPlane(this, mFrustum[2], mCornerA[2], mCornerB[2], normal);
        break;
    }
}
#endif

void E3DWindow::CalcViewport()
{
    mOutputViewport.left = mViewportRect.left * mWindowMat.m[0][0] + mWindowMat.m[3][0];
    mOutputViewport.top = mViewportRect.top * mWindowMat.m[1][1] + mWindowMat.m[3][1];
    mOutputViewport.right = mViewportRect.right * mWindowMat.m[0][0] + mWindowMat.m[3][0];
    mOutputViewport.bottom = mViewportRect.bottom * mWindowMat.m[1][1] + mWindowMat.m[3][1];
    CalcViewportStructures();
}

// CalcViewport the other way.
// EWindow's matrix the other way, one axis each. Names ours.
static inline f32 UnmapX(const EMat4 &mat, f32 x) { return (x - mat.m[3][0]) / mat.m[0][0]; }
static inline f32 UnmapY(const EMat4 &mat, f32 y) { return (y - mat.m[3][1]) / mat.m[1][1]; }

void E3DWindow::CalcViewportRect()
{
    mViewportRect.left = UnmapX(mWindowMat, mOutputViewport.left);
    mViewportRect.top = UnmapY(mWindowMat, mOutputViewport.top);
    mViewportRect.right = UnmapX(mWindowMat, mOutputViewport.right);
    mViewportRect.bottom = UnmapY(mWindowMat, mOutputViewport.bottom);
    CalcViewportStructures();
}

E3DWindow::~E3DWindow()
{
}

EWindow *E3DWindow::Cast3DWindow()
{
    return this;
}

void E3DWindow::SetLookAt(const EMat4 &lookAt)
{
    EMat4 *matrix = &mLookAt;
    *matrix = lookAt;
    mCamera.Invert(lookAt);
    LookAtMatrixChanged();
}

void E3DWindow::SetLookAt(const EVec3 &eye, const EVec3 &at, const EVec3 &up)
{
    mCamera.LookAtPos(eye, at, up);
    mLookAt.Invert(mCamera);
    LookAtMatrixChanged();
}

void E3DWindow::SetViewport(const TRect<f32> &rect)
{
    mViewportRect = rect;
    SetClip(rect);
    CalcViewport();
}

void E3DWindow::CalcLookAtDotProjection()
{
    mLookAtProjection.Mult4x4(mLookAt, mProjection);
    CalcViewportStructures();
}

void E3DWindow::Select(ERC *rc)
{
    EWindow::Select(rc);
    mOutputViewport = mOutputCoords;
    OutputCoordinatesChanged();
    CalcViewportRect();
    rc->Viewport(&mViewport);
    rc->ViewMatrix(&mLookAt, 0, 0.0f);
    rc->ProjectionMatrix(&mProjection);
}

void E3DWindow::InputCoordinatesChanged()
{
    CalcViewportRect();
}

void E3DWindow::OutputCoordinatesChanged()
{
    CalcViewport();
}

void E3DWindow::GetFOVLengths(f32 *width, f32 *height)
{
    *height = 1.0f / mProjection.m[1][1];
    *width = 1.0f / mProjection.m[0][0];
}

void E3DWindow::SetFrustumType(int type)
{
    if (mFrustumType != type) {
        mFrustumType = type;
        CalcViewportStructures();
    }
}

void E3DWindow::SetProjection(f32 fieldOfView, f32 aspect, f32 nearPlane, f32 farPlane)
{
    EMat4 projection;
    projection.Projection(fieldOfView, aspect, nearPlane, farPlane);
    mFieldOfView = fieldOfView;
    mAspect = aspect;
    mNear = nearPlane;
    field_0x2f4 = 3.2f;
    if (nearPlane < 3.2f)
        field_0x2f4 = nearPlane;
    mFar = farPlane;
    mProjection = projection;
    ProjectionMatrixChanged();
}

void E3DWindow::ProjectionMatrixChanged()
{
    mInverseProjection = mProjection;
    f32 *rows[4];
    rows[0] = mInverseProjection.m[0];
    rows[1] = mInverseProjection.m[1];
    rows[2] = mInverseProjection.m[2];
    rows[3] = mInverseProjection.m[3];
    MatrixInvert(rows, 4);
    CalcLookAtDotProjection();
}
