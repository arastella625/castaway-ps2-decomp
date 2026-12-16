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

void InteractorModule::CursorMovementTracker::Update(const EVec2 &stick, EVec2 &pos, EVec2 &out, bool raw)
{
    if (UISimulatorSupport::IsG2DSpawned())
        return;
    mStick = stick;
    field_0x28 = raw;
    UpdateCursorPositionFromJoystick();
    if (mX < field_0x10 || mX > field_0x14 || mY < field_0x18 || mY > field_0x1c) {
        if (mX > field_0x14)
            mX = field_0x14;
        if (mX < field_0x10)
            mX = field_0x10;
        if (mY > field_0x1c)
            mY = field_0x1c;
        if (mY < field_0x18)
            mY = field_0x18;
    }
    CURTarget::Instance()->SetPosition(mX, mY);
    pos.x = mX;
    pos.y = mY;
    if (raw)
        out = stick;
    else
        out = stick * field_0x4;
}
