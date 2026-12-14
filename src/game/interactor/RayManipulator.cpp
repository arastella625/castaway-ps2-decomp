#include "game/interactor/RayManipulator.h"

void InteractorModule::RayManipulator::UpdateObjectGrabOffset(const EVec3 &a)
{
}

// Interactor's version, then the cursor's z over the extents' second word; the Wii build
// writes the same offset.
void InteractorModule::RayManipulator::GetInteractorInfo(InteractorInfo &info)
{
    info.x = mPos.x;
    info.y = mPos.y;
    info.extents = mExtents;
    info.extents.y = mPos.z;
}

int InteractorModule::RayManipulator::AllowCursorNavigate() const
{
    return m_blueprintMode;
}
