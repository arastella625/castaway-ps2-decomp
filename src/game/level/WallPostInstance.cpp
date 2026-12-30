#include "game/level/EMidLotInstance.h"
#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "game/EHouse.h"
#include "game/interactor/InteractorVisualizer.h"

// The posts stand on the lot's ground, so their bounds move up by the lot's grid height.
int WallPostInstance::VisibilityTest(E3DWindow &window)
{
    EBound3 bounds(mBounds);
    f32 offset = InteractorModule::InteractorVisualizer::s_gridDrawOffset[_globals.mHouse->GetLotNum() - 1];
    bounds.mMin.z += offset;
    bounds.mMax.z += offset;
    if (mHidden == 1)
        return 1;
    return window.Test(bounds);
}
