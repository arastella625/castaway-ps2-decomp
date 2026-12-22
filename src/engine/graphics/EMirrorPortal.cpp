#include "engine/graphics/EMirrorPortal.h"
#include "engine/manager/EShaderManager.h"
#include "game/level/EResource.h"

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
