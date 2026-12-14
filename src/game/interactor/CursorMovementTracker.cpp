#include "game/interactor/CursorMovementTracker.h"
#include "game/ui/core/CURTarget.h"

InteractorModule::CursorMovementTracker::CursorMovementTracker(int a, int b, int c, int d)
{
    field_0x8 = 0;
    mX = 0;
    mY = 0;
    field_0x28 = 0;
    field_0x18 = c;
    field_0x1c = d;
    field_0x0 = 400.0f;
    field_0x10 = a;
    field_0x14 = b;
    mEdgeFuzziness = 20;
    CURTarget::Instance()->SetPosition(mX, mY);
}

void InteractorModule::CursorMovementTracker::SetEdgeFuzziness(int size)
{
    mEdgeFuzziness = size;
}
