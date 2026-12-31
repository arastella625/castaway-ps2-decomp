#include "base/core/EContainerStream.h"
#include "common/EVec3Length.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/resource/ERModel.h"
#include "game/EIWallPart.h"
#include "game/level/ELevelDrawData.h"

// Wii's name. The walls' shadows on the ground outside, for light from one direction. The box a
// shadow can reach has each side's corner nearer to the light at the ground and the other one moved
// by the wall's height; a wall between inside and outside that faces away has none.
void EIWallPart::DrawOutsideShadows(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                                    ELevelDrawData &data)
{
    EVec3 dir;
    dir.x = pos.x;
    dir.y = pos.y;
    dir.z = pos.z - 0.4f;
    Normalize(dir);
    dir.z = -1.0f / dir.z;
    f32 x = dir.x * dir.z;
    f32 y = dir.y * dir.z;
    EBound3 floats(0.0f);
    // Which of a box's six floats holds the height for each side of the shadow's box.
    int minY = &floats.mMin.z - &floats.mMin.x;
    int maxY = &floats.mMax.z - &floats.mMin.x;
    int minX = minY;
    int maxX = maxY;
    if (x < 0.0f) {
        minX = maxY;
        maxX = minY;
    }
    if (y < 0.0f) {
        int swap = minY;
        minY = maxY;
        maxY = swap;
    }
    data.ViewMatrix(&data.mViewMatrix);
    for (NLIteratorPtrType *node = instances.Head(); node; node = node->mNext) {
        EIWallPart *wall = (EIWallPart *)instances.GetValue(node);
        if (wall->mRooms[1] != wall->mRooms[0] && wall->mNormal.x * dir.x + wall->mNormal.y * dir.y < 0.0f)
            continue;
        const f32 *bounds = &wall->GetBounds()->mMin.x;
        EBound3 box(0.0f);
        box.mMin.x = bounds[0] + x * bounds[minX];
        box.mMin.y = bounds[1] + y * bounds[minY];
        box.mMax.x = bounds[3] + x * bounds[maxX];
        box.mMax.y = bounds[4] + y * bounds[maxY];
        if (data.mWindow->TestAsRect(box))
            continue;
        data.mRC->ModelMatrices(wall->GetDrawMatrix(), 1);
        int digest = wall->mData.mNumDigests > 1;
        data.ChangeShaderShadow(wall->mData.mDigests[digest].mShader);
        ((ERModel *)wall->mShadowModel)->DrawGeometry(data.mRC);
    }
    data.DirtyModelMatrix();
}
