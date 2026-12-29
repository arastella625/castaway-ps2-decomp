#include "game/interactor/CursorMovementTracker.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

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

void InteractorModule::CursorMovementTracker::Update(const EVec2 &stick, EVec2 &pos, EVec2 &out, bool raw,
                                                   const EVec2 &cursor)
{
    UpdateInline(stick, pos, out, raw);
}
