#include "engine/graphics/EMirrorPortal.h"
#include "common/EVec3Length.h"
#include "common/EVecMath.h"
#include "engine/manager/EShaderManager.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "game/level/EResource.h"
#include "base/core/engine/dependencies/EAHeap.h"

static inline void *AllocAligned(u32 size)
{
    return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
}

static inline void FreeMatrix(EMat4 *matrix)
{
    MainHeap()->Free(matrix);
}

EMirrorPortal::EMirrorPortal() : mFieldOfView(45.0f)
{
    mVertices = 0;
    mNumCorners = 4;
    field_0x3c = 0;
    field_0x40 = 0;
    mMirrorShader = 0;
    mNearPlane = 0.0001f;
    mFarPlane = 1000.0f;
    mRendering = false;
    mVertices = (EMirrorVertex *)AllocAligned(4 * sizeof(EMirrorVertex));
    field_0x40 = (EMat4 *)AllocAligned(sizeof(EMat4));
    field_0x3c = (EMat4 *)AllocAligned(sizeof(EMat4));
}

EMirrorPortal::~EMirrorPortal()
{
    if (mMirrorShader) {
        mMirrorShader->DelRef();
        mMirrorShader = 0;
    }
    MainHeap()->Free(mVertices);
    FreeMatrix(field_0x40);
    field_0x40 = 0;
    FreeMatrix(field_0x3c);
    field_0x3c = 0;
}

// Wii: both are plain stores, in engine/graphics.
void EMirrorPortal::SetNumCorners(int count)
{
    mNumCorners = count;
}

void EMirrorPortal::SetCorner(int index, const EVec3 &corner)
{
    mCorners[index] = corner;
}

void EMirrorPortal::SetMirrorShader(u32 shader)
{
    if (mMirrorShader) {
        mMirrorShader->DelRef();
        mMirrorShader = 0;
    }
    mMirrorShader = (ERShader *)_shaderman.AddRef(shader, 0, 0);
}

// E3DWindow::SetLookAt, which both functions below inline.
static inline void SetWindowLookAt(E3DWindow &window, const EMat4 &lookAt)
{
    EMat4 *matrix = &window.mLookAt;
    *matrix = lookAt;
    window.mCamera.Invert(lookAt);
    window.LookAtMatrixChanged();
}

void EMirrorPortal::StartRendering(E3DWindow &window, ERC *erc)
{
    if (mRendering)
        return;
    mRendering = true;
    CalcMirrorMatrix();
    BuildPortalGeometry();
    PushPortal(window);
    InitRC(erc);
    erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f), EVec2(0.0f), EVec4(1.0f), 0.0f);
    EMat4 projection;
    projection.Projection(mFieldOfView * _pGfx->mActualScreenYSize / _pGfx->mActualScreenXSize,
                          _pGfx->GetScreenAspect(), mNearPlane, mFarPlane);
    erc->ProjectionMatrix(&projection);
    erc->ModelMatrixId();
    erc->TriStrip((const EGEVert *)mVertices, 4);
    window.Select(erc);
}

void EMirrorPortal::StopRendering(E3DWindow &window, ERC *erc)
{
    if (!mRendering)
        return;
    PopPortal(window);
    window.Select(erc);
    InitRC(erc);
    erc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    if (mMirrorShader) {
        mMirrorShader->Select(erc, 0);
        erc->ZTest(true, 2, 0, 0);
        erc->ModelMatrixId();
        erc->TriStrip((const EGEVert *)mVertices, 4);
    }
    mRendering = false;
}

// The matrix that mirrors a point in the portal's plane: turn the plane's normal onto the nearest
// axis, flip that axis, and turn back.
void EMirrorPortal::CalcMirrorMatrix()
{
    EVec3 normal = Cross(mCorners[1] - mCorners[0], mCorners[2] - mCorners[1]);
    Normalize(normal);
    int flip = 2;
    EVec3 axis(0.0f, 0.0f, 1.0f);
    f32 angle = acosf(Dot(normal, axis));
    if (angle > 3.0543265f) {
        flip = 1;
        axis.Set(0.0f, 1.0f, 0.0f);
        // z is left out: the axis has none.
        angle = acosf(normal.x * axis.x + normal.y * axis.y);
    }
    EVec3 around = Cross(normal, axis);
    Normalize(around);
    EMat4 mat;
    mat.Rotate(around, angle);
    mat.PreTranslate(-mCorners[0]);
    EVec3 scale(1.0f);
    scale[flip] = -1.0f;
    mat.PostScale(scale);
    EMat4 back;
    back.Rotate(around, -angle);
    back.PostTranslate(mCorners[0]);
    EMat4 result;
    result.Mult4x4(mat, back);
    *field_0x40 = result;
}

void EMirrorPortal::InitRC(ERC *erc)
{
    erc->Texture(0, 0);
    erc->SetGeometryModes(0);
    erc->SetRasterModes(0x48, 0);
    erc->SetBlendMode(2, 2, 2, 1, 0.0f, 0);
    erc->ZTest(true, 1, 0, 0);
    erc->AlphaTest(false, 5, 0.5f, 0);
    erc->SetCombineMode(0, 0);
}

// The strip takes the corners in the order 0, 1, 3, 2.
static inline void SetPosition(EVec4 &to, const EVec3 &from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
    to.w = 1.0f;
}

void EMirrorPortal::BuildPortalGeometry()
{
    for (int i = 0; i < mNumCorners; i++) {
        EMirrorVertex *vertex = &mVertices[i];
        int corner;
        switch (i) {
        case 3:
            corner = 2;
            break;
        case 2:
            corner = 3;
            break;
        default:
            corner = i;
            break;
        }
        SetPosition(vertex->mPosition, mCorners[corner]);
        vertex->field_0x10.x = 0.0f;
        vertex->field_0x10.y = 0.0f;
        vertex->field_0x10.z = 0.0f;
        vertex->field_0x10.w = 0.0f;
        vertex->mColor[0] = 0;
        vertex->mColor[1] = 0;
        vertex->mColor[2] = 0;
        vertex->mColor[3] = 0xFF;
    }
    mVertices[0].mUV.x = 0.0f;
    mVertices[0].mUV.y = 0.0f;
    mVertices[1].mUV.x = 1.0f;
    mVertices[1].mUV.y = 0.0f;
    mVertices[2].mUV.x = 0.0f;
    mVertices[2].mUV.y = 1.0f;
    mVertices[3].mUV.x = 1.0f;
    mVertices[3].mUV.y = 1.0f;
}

void EMirrorPortal::PushPortal(E3DWindow &window)
{
    EMat4 lookAt;
    EMat4 *current = &window.mLookAt;
    *field_0x3c = *current;
    lookAt.Mult4x4(*field_0x40, *current);
    SetWindowLookAt(window, lookAt);
}

void EMirrorPortal::PopPortal(E3DWindow &window)
{
    SetWindowLookAt(window, *field_0x3c);
}
