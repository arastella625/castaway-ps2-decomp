#include "engine/graphics/EMirrorPortal.h"
#include "engine/manager/EShaderManager.h"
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
    mVertices = AllocAligned(0x140);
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
    mMirrorShader = _shaderman.AddRef(shader, 0, 0);
}
