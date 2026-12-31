#include "game/interactor/CursorMovementTracker.h"
#include "common/FastSqrt.h"
#include "common/eastl.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

extern f32 _dt;

// Wii: Mag__5EVec2CFv, Normalize__5EVec2Fv and __ml__5EVec2CFRC5EVec2, inlined on PS2.
static inline f32 Mag(const EVec2 &v)
{
    return fastsqrtf(v.x * v.x + v.y * v.y);
}

static inline void Normalize(EVec2 &v)
{
    f32 length = Mag(v);
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline f32 Dot(const EVec2 &a, const EVec2 &b)
{
    return a.x * b.x + a.y * b.y;
}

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

f32 InteractorModule::CursorMovementTracker::GetEdgeInfluence(int full, int edge, int position)
{
    f32 influence =
        (f32)(position - full) / (f32)(edge - full);
    influence = eastl::min(influence, 1.0f);
    influence = eastl::max(influence, 0.0f);
    return influence;
}

#ifdef NON_MATCHING
// 3 words too long (119 for 116). With -ffast-math it matches as it stands: the game adds the
// zeros of the four vectors away, and without the flag GCC keeps the additions. Tried without
// it: the sum in pairs, a named sum, += and three ways to write the operator (57 to 60 words).
f32 InteractorModule::CursorMovementTracker::GetTotalBorderInfluence(int x, int y, EVec2 *direction)
{
    f32 left = GetEdgeInfluence(field_0x10 + mEdgeFuzziness, field_0x10, x);
    f32 right = GetEdgeInfluence(field_0x14 - mEdgeFuzziness, field_0x14, x);
    f32 top = GetEdgeInfluence(field_0x18 + mEdgeFuzziness, field_0x18, y);
    f32 bottom = GetEdgeInfluence(field_0x1c - mEdgeFuzziness, field_0x1c, y);
    f32 total = eastl::max(eastl::max(left, right), eastl::max(top, bottom));
    if (direction) {
        EVec2 fromLeft(-left, 0.0f);
        EVec2 fromRight(right, 0.0f);
        EVec2 fromTop(0.0f, -top);
        EVec2 fromBottom(0.0f, bottom);
        *direction = fromLeft + fromRight + fromTop + fromBottom;
        Normalize(*direction);
    }
    return total;
}
#endif

void InteractorModule::CursorMovementTracker::UpdateCurrentFuzzyEdgeInfluence(int x, int y)
{
    EVec2 border;
    f32 influence = GetTotalBorderInfluence(mX, mY, &border);
    EVec2 move((f32)x, (f32)-y);
    Normalize(move);
    field_0x4 = influence * eastl::max(0.0f, Dot(border, move));
}

void InteractorModule::CursorMovementTracker::UpdateCursorPositionFromJoystick()
{
    if (field_0x28)
        return;
    f32 x = 0.0f, y = 0.0f;
    f32 dt = _dt;
    f32 acceleration = 800.0f;
    if (field_0x8 < 0.0f)
        field_0x8 = 0.0f;
    if (dt < 0.0f)
        dt = 0.0f;
    x = mStick.x;
    y = mStick.y;
    EVec2 stick(mStick);
    f32 most = field_0x0 * eastl::min(Mag(stick), 1.0f);
    f32 speed = dt * 0.5f * acceleration + field_0x8;
    speed = eastl::min(speed, most);
    field_0x8 += dt * acceleration;
    field_0x8 = eastl::min(field_0x8, most);
    int moveX = eastl::min((int)(speed * dt * x), 50);
    int moveY = eastl::min((int)(speed * dt * y), 50);
    UpdateCurrentFuzzyEdgeInfluence(moveX, moveY);
    moveX = (int)(moveX * (1.0f - field_0x4));
    moveY = (int)(moveY * (1.0f - field_0x4));
    mX += moveX;
    mY -= moveY;
}
