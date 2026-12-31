// The game calls CTilePt's copies here (ForcePointDir).
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/InteractorManager.h"
#include "common/EVec2.h"
#include "common/EVec3Length.h"
#include "common/FastSqrt.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/CTilePt.h"

// How the build tools turn the stick and the camera into a direction: free functions of the
// namespace.

extern "C" f32 atan2f(f32 y, f32 x);
extern f32 _dt;

// Wii: Normalize__5EVec2Fv, inlined on PS2.
static inline void Normalize(EVec2 &v)
{
    f32 length = fastsqrtf(v.x * v.x + v.y * v.y);
    if (length != 0.0f)
        v *= 1.0f / length;
}

// Names ours: the temporary comes back by reference, and the caller copies it.
static inline const EVec3 &Normalized(const EVec3 &v)
{
    Normalize((EVec3 &)v);
    return v;
}

// Wii: __vc__5EVec2Fi.
static inline f32 &At(EVec2 &v, int i)
{
    return (&v.x)[i];
}

// Wii: ESimsCam's GetEye and GetTarget.
static inline const EVec3 &GetEye(const ESimsCam *camera)
{
    return camera->mEye;
}

static inline const EVec3 &GetTarget(const ESimsCam *camera)
{
    return camera->mTarget;
}

#ifdef NON_MATCHING
// 91 of 134 words. With -ffast-math it matches as it stands: the game leaves the cleared z out of
// the length. Clearing z after a length on the ground alone comes to 24 words, all of them when
// the stick's floats are loaded; seven forms of that tried.
// The way the stick points on the ground, for the way the camera looks. `stickAngle` gets the
// stick's own angle.
f32 InteractorModule::GetCameraRelativeStickAngle(EVec2 &stick, ESimsCam *camera, f32 *stickAngle)
{
    EVec3 direction(At(stick, 0), At(stick, 1), 0.0f);
    EVec3 eye(GetEye(camera));
    EVec3 target(GetTarget(camera));
    EVec3 view = target - eye;
    view.z = 0.0f;
    Normalize(view);    f32 cameraAngle = atan2f(view.y, view.x);
    Normalize(direction);
    f32 angle = atan2f(-direction.y, -direction.x);
    if (stickAngle)
        *stickAngle = angle;
    angle += cameraAngle;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    return angle;
}
#endif

// The stick moves the cursor along the way the camera looks, faster past the camera's edge value.
void InteractorModule::MoveCursorAlongCameraTargetVector(EVec3 &pos, EVec2 &axis, ESimsCam *camera, f32 speed)
{
    if (!camera)
        return;
    bool fixed = camera->GetMode() == ESimsCam::kModeStatic;
    if (!fixed) {
        axis.x *= axis.x < 0.0f ? -axis.x : axis.x;
        At(axis, 1) *= At(axis, 1) < 0.0f ? -At(axis, 1) : At(axis, 1);
    }
    f32 dt = _dt;
    if (dt > 0.1f)
        dt = 0.1f;
    EVec3 move(axis.x * speed * dt, axis.y * speed * dt, 0.0f);
    f32 edge = camera->mParams->field_0x80 * camera->mParams->field_0x80;
    if (axis.x > edge || axis.x < -edge)
        move.x *= camera->mParams->field_0x7c;
    if (axis.y > edge || axis.y < -edge)
        move.y *= camera->mParams->field_0x7c;
    if (move.x != 0.0f || move.y != 0.0f) {
        EMat4 turn;
        if (fixed) {
            turn.RotateZ((camera->GetRotAng() - 90.0f) * 0.017453294f);
        } else {
            EVec3 eye(GetEye(camera));
            EVec3 target(GetTarget(camera));
            EVec3 ahead(Normalized(target - eye));
            f32 angle = -atan2f(ahead.x, ahead.y);
            turn.RotateZ(angle);
        }
        move = move * turn;
        pos += move;
    }
    camera->ValidateCursorPosition(&pos);
}

// The same by a whole tile: to a corner in the nearest of eight directions, or to a tile's middle.
void InteractorModule::MoveCursorOneTileAlongCameraTargetVector(EVec3 &pos, EVec2 &axis, ESimsCam *camera, IMSnapType type)
{
    if (!camera)
        return;
    bool fixed = camera->GetMode() == ESimsCam::kModeStatic;
    EVec3 move(axis.x, axis.y, 0.0f);
    SnapPositionToTile(pos, pos, type);
    Normalize(move);
    if (move.x != 0.0f || move.y != 0.0f) {
        EMat4 turn;
        if (fixed) {
            turn.RotateZ((camera->GetRotAng() - 90.0f) * 0.017453294f);
        } else {
            EVec3 eye(GetEye(camera));
            EVec3 target(GetTarget(camera));
            EVec3 ahead(Normalized(target - eye));
            f32 angle = -atan2f(ahead.x, ahead.y);
            turn.RotateZ(angle);
        }
        move = move * turn;
        if (type == kSnapCorner) {
            if (move.x > 0.3827f)
                pos.x += 1.0f;
            else if (move.x < -0.3827f)
                pos.x -= 1.0f;
            if (move.y > 0.3827f)
                pos.y += 1.0f;
            else if (move.y < -0.3827f)
                pos.y -= 1.0f;
        } else if (type == kSnapCenter) {
            move *= 1.42f;
            pos += move;
            SnapPositionToTile(pos, pos, kSnapCenter);
        }
    }
    camera->ValidateCursorPosition(&pos);
}

// Whether the camera sees the side a quarter turn clockwise from the line, taken in the order
// ForcePointDir gives it. `point` gets a step of a quarter tile to the side it sees.
int InteractorModule::GetVisibleSideOfWall(ESimsCam *camera, const EVec3 &from, const EVec3 &to, EVec3 *point)
{
    EVec2 start, end;
    start.x = from.x;
    start.y = from.y;
    end.x = to.x;
    end.y = to.y;
    if (start.x == end.x) {
        f32 low = end.y <? start.y;
        f32 high = end.y >? start.y;
        start.y = low;
        end.y = high;
    } else if (start.y == end.y) {
        f32 low = end.x <? start.x;
        f32 high = end.x >? start.x;
        start.x = low;
        end.x = high;
    } else {
        f32 slope =
            (end.y - start.y) / (end.x - start.x);
        if (slope > 0.0f) {
            if (start.x > end.x) {
                EVec2 swap(start);
                start = end;
                end = swap;
            }
        } else if (start.y > end.y) {
            EVec2 swap(start);
            start = end;
            end = swap;
        }
    }
    EVec2 along = end - start;
    EVec2 side(along.y, -along.x);
    Normalize(side);
    EVec2 view((const EVec2 &)Normalized(GetEye(camera) - GetTarget(camera)));
    bool visible = view.x * side.x + view.y * side.y > 0.0f;
    side *= -0.25f;
    if (point) {
        point->Set(side.x, side.y, 0.0f);
        *point = visible ? -*point : *point;
    }
    return visible;
}

// Orders the two ends of a line, and moves it a tile on when that swaps them.
void InteractorModule::ForcePointDir(CTilePt &from, CTilePt &to)
{
    CTilePt start(from);
    CTilePt end(to);
    if (start.mX == end.mX) {
        s8 low = start.mY < end.mY ? start.mY : end.mY;
        s8 high = start.mY > end.mY ? start.mY : end.mY;
        start.mY = low;
        end.mY = high;
        if (start != from) {
            start.mY++;
            end.mY++;
        }
    } else if (start.mY == end.mY) {
        s8 low = start.mX < end.mX ? start.mX : end.mX;
        s8 high = start.mX > end.mX ? start.mX : end.mX;
        start.mX = low;
        end.mX = high;
        if (start != from) {
            start.mX++;
            end.mX++;
        }
    } else {
        f32 slope =
            (f32)(end.mY - start.mY) / (f32)(end.mX - start.mX);
        if (slope > 0.0f) {
            if (start.mX > end.mX) {
                CTilePt swap(start);
                start = end;
                end = swap;
            }
            if (start != from) {
                start.mY++;
                start.mX++;
                end.mY++;
                end.mX++;
            }
        } else {
            if (start.mY > end.mY) {
                CTilePt swap(start);
                start = end;
                end = swap;
            }
            if (start != from) {
                start.mY++;
                start.mX--;
                end.mY++;
                end.mX--;
            }
        }
    }
    from = start;
    to = end;
}
