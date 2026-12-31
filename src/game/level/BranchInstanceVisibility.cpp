#include "common/EVec3Length.h"
#include "engine/graphics/E3DWindow.h"
#include "game/level/EMidLotInstance.h"

// In sight while a sphere around its root, as large as the branch is long, is.
int BranchInstance::VisibilityTest(E3DWindow &window)
{
    EVec3 branch = mBounds.mMax - mBounds.mMin;
    f32 length = Mag(branch);
    EVec3 root = *(const EVec3 *)&mAnim.Controller()->GetNodeMatrix(0)->m[3][0];
    EBoundSphere sphere(root, length);
    if (field_0x4 == 1)
        return 1;
    return window.Test(sphere);
}
