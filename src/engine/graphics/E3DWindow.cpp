#define E3DWINDOW_DEFINES_DESTRUCTOR
#include "engine/graphics/E3DWindow.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/ERC.h"

#pragma implementation "engine/graphics/E3DWindow.h"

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

void E3DWindow::CalcViewport()
{
    mOutputViewport.left = mViewportRect.left * mWindowMat.m[0][0] + mWindowMat.m[3][0];
    mOutputViewport.top = mViewportRect.top * mWindowMat.m[1][1] + mWindowMat.m[3][1];
    mOutputViewport.right = mViewportRect.right * mWindowMat.m[0][0] + mWindowMat.m[3][0];
    mOutputViewport.bottom = mViewportRect.bottom * mWindowMat.m[1][1] + mWindowMat.m[3][1];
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
