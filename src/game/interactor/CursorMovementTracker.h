#ifndef GAME_INTERACTOR_CURSORMOVEMENTTRACKER_H
#define GAME_INTERACTOR_CURSORMOVEMENTTRACKER_H

#include "common/EVec2.h"
#include "common/types.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

namespace InteractorModule {

// Wii: InteractorModule::CursorMovementTracker, which moves a screen cursor from the stick
// and slows it near the edges. The size is not proven: 0x34 is the span LSMTarget gives it, up
// to its cursor at 0x19C.
class CursorMovementTracker {
public:
    CursorMovementTracker(int a, int b, int c, int d); // 0x176ED8
    // For the interactors' constructors, which inline the one above (InitInline).
    CursorMovementTracker() {}
    void SetEdgeFuzziness(int size); // 0x176F48
    void SetCursor(int x, int y); // 0x176F50
    void Reset();                 // 0x176F98
    // The three above are also inlined in the interactors.
    inline void InitInline(int a, int b, int c, int d);
    inline void SetCursorInline(int x, int y);
    inline void ResetInline();
    inline void UpdateInline(const EVec2 &stick, EVec2 &pos, EVec2 &out, int raw);

    // Moves the cursor by the stick and clamps it to the box; `out` gets the stick, scaled by
    // the speed when the stick moves it.
    // The last parameter, unused on PS2, is the controller's own cursor on the Wii.
    void Update(const EVec2 &stick, EVec2 &pos, EVec2 &out, bool raw,
                const EVec2 &cursor = EVec2(0.0f)); // 0x177170
    void UpdateCursorPositionFromJoystick(); // 0x14F1F8, Wii's name
    // Wii's names. How far into the fuzzy edge a position is, 0 to 1; the most of the four
    // edges, with the way out; and what a move toward it is slowed by.
    f32 GetEdgeInfluence(int full, int edge, int position);           // 0x176FD0
    f32 GetTotalBorderInfluence(int x, int y, EVec2 *direction);      // 0x14F028
    void UpdateCurrentFuzzyEdgeInfluence(int x, int y);               // 0x177068

    f32 field_0x0;    // 0x00  400 after the constructor
    f32 field_0x4;    // 0x04  UpdateCurrentFuzzyEdgeInfluence's result
    f32 field_0x8;    // 0x08  the speed, up to field_0x0
    int mEdgeFuzziness; // 0x0c  Wii SetEdgeFuzziness; 20 after the constructor
    int field_0x10;   // 0x10  the constructor's four: the box's left, right, top and bottom,
    int field_0x14;   // 0x14  by the Wii, which widens the second for wide screens
    int field_0x18;   // 0x18
    int field_0x1c;   // 0x1c
    int mX;           // 0x20  the cursor
    int mY;           // 0x24
    int field_0x28;   // 0x28
    EVec2 mStick;     // 0x2c
};

inline void CursorMovementTracker::InitInline(int a, int b, int c, int d)
{
    field_0x0 = 400.0f;
    field_0x8 = 0.0f;
    mEdgeFuzziness = 20;
    field_0x10 = a;
    field_0x14 = b;
    field_0x18 = c;
    field_0x1c = d;
    mX = 0;
    mY = 0;
    field_0x28 = 0;
    CURTarget::Instance()->SetPosition(mX, mY);
}

inline void CursorMovementTracker::SetCursorInline(int x, int y)
{
    mX = x;
    mY = y;
    CURTarget::Instance()->SetPosition(x, y);
}

inline void CursorMovementTracker::ResetInline()
{
    field_0x8 = 0.0f;
    CURTarget::Instance()->SetPosition(mX, mY);
}

inline void CursorMovementTracker::UpdateInline(const EVec2 &stick, EVec2 &pos, EVec2 &out, int raw)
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

} // namespace InteractorModule

#endif
