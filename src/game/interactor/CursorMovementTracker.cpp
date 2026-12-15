#include "game/interactor/CursorMovementTracker.h"
#include "game/ui/core/CURTarget.h"

InteractorModule::CursorMovementTracker::CursorMovementTracker(int a, int b, int c, int d)
{
    InitInline(a, b, c, d);
}

void InteractorModule::CursorMovementTracker::SetEdgeFuzziness(int size)
{
    mEdgeFuzziness = size;
}

void InteractorModule::CursorMovementTracker::SetCursor(int x, int y)
{
    SetCursorInline(x, y);
}

void InteractorModule::CursorMovementTracker::Reset()
{
    ResetInline();
}
