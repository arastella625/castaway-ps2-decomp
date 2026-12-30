#define CTILEPT_DECLARE_ONLY // the game calls the constructor and destructor here
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "game/Intersection.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

// Wii's name. Where the moving circle meets the segment between the two points.
bool GetCircleSegmentClosedIX(const EVec2 &center, f32 radius, const EVec2 &move, const EVec2 &start,
                              const EVec2 &end, Intersection &hit, bool twoSided); // 0x34C1A8

// Wii: EVec2's operators, inlined on PS2.
static inline EVec2 Minus(const EVec2 &a, const EVec2 &b)
{
    return EVec2(a.x - b.x, a.y - b.y);
}
static inline EVec2 Plus(const EVec2 &a, const EVec2 &b)
{
    return EVec2(a.x + b.x, a.y + b.y);
}
static inline EVec2 Negative(const EVec2 &v)
{
    return EVec2(-v.x, -v.y);
}
static inline f32 Dot(const EVec2 &a, const EVec2 &b)
{
    return a.x * b.x + a.y * b.y;
}
// Wii: __ct__5EVec3FRC5EVec2.
static inline EVec3 ToEVec3(const EVec2 &v)
{
    return EVec3(v.x, v.y, 0.0f);
}

// Wii: CollisionMap::IsMeshUnroutable, inlined here.
static inline bool MeshUnroutable(const EVec3 &pos, RaycastLastHit &last)
{
    f32 height;
    if (ERLevel::FindOuterLotIntersectionDown(pos, 1000.0f, height, &last)) {
        if (last.mSurface & 0x10)
            return false;
    }
    return true;
}

// Wii: IsDoorStyle and IsDoorlikeStyle, functions there; the second adds the archways.
static inline int IsDoorStyle(int style)
{
    return style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17;
}
static inline int IsDoorlikeStyle(int style)
{
    return IsDoorStyle(style) || (style >= 0x11 && style <= 0x15);
}

// The rows and columns the circle passes over, and the walls between them, first the sides it
// moves towards and then the diagonals. With `slide` the answer is where the circle ends after
// sliding along the wall, else where it meets it.
bool CollisionMap::DoesCollideEnvironment(const EVec2 &from, const EVec2 &to, f32 radius, bool slide,
                                          bool ghost, bool checkMesh, EVec2 &hit, RaycastLastHit *last)
{
    if (from.x == to.x && from.y == to.y)
        return false;
    EVec2 move = Minus(to, from);
    int maxRow;
    int minRow;
    int maxColumn;
    int minColumn;
    if (move.y < 0.0f) {
        maxRow = (int)(from.y + radius - 0.01f) + 1;
        minRow = (int)(to.y - radius + 0.01f) - 1;
    } else {
        maxRow = (int)(to.y + radius - 0.01f) + 1;
        minRow = (int)(from.y - radius + 0.01f) - 1;
    }
    if (move.x < 0.0f) {
        maxColumn = (int)(from.x + radius - 0.01f) + 1;
        minColumn = (int)(to.x - radius + 0.01f) - 1;
    } else {
        maxColumn = (int)(to.x + radius - 0.01f) + 1;
        minColumn = (int)(from.x - radius + 0.01f) - 1;
    }
    bool unroutable = false;
    bool found = false;
    Intersection closest;
    Intersection test;
    bool diagonal = false;
    for (int row = minRow; row <= maxRow && !unroutable; row++) {
        for (int column = minColumn; column <= maxColumn && !unroutable; column++) {
            if (move.x > 0.0f && !unroutable) {
                if (IsMoveBlocked(ToEVec3(to), row, column, ghost, checkMesh, unroutable, 2)) {
                    found = found || unroutable;
                    if (!unroutable
                        && GetCircleSegmentClosedIX(from, radius, move, EVec2(column, row + 1),
                                                    EVec2(column, row), test, false)) {
                        found = true;
                        closest.AssignIfCloser(test);
                    }
                }
            } else if (!unroutable) {
                if (IsMoveBlocked(ToEVec3(to), row, column, ghost, checkMesh, unroutable, 8)) {
                    found = found || unroutable;
                    if (!unroutable
                        && GetCircleSegmentClosedIX(from, radius, move, EVec2(column + 1, row),
                                                    EVec2(column + 1, row + 1), test, false)) {
                        found = true;
                        closest.AssignIfCloser(test);
                    }
                }
            }
            if (move.y > 0.0f && !unroutable) {
                if (IsMoveBlocked(ToEVec3(to), row, column, ghost, checkMesh, unroutable, 1)) {
                    found = found || unroutable;
                    if (!unroutable
                        && GetCircleSegmentClosedIX(from, radius, move, EVec2(column, row),
                                                    EVec2(column + 1, row), test, false)) {
                        found = true;
                        closest.AssignIfCloser(test);
                    }
                }
            } else if (!unroutable) {
                if (IsMoveBlocked(ToEVec3(to), row, column, ghost, checkMesh, unroutable, 4)) {
                    found = found || unroutable;
                    if (!unroutable
                        && GetCircleSegmentClosedIX(from, radius, move, EVec2(column + 1, row + 1),
                                                    EVec2(column, row + 1), test, false)) {
                        found = true;
                        closest.AssignIfCloser(test);
                    }
                }
            }
            CTilePt tile(row, column, 0);
            if (!GetFixedWorld()->OutOfBounds(tile) && !ghost) {
                TileWalls walls = GetFixedWorld()->GetWall(tile);
                if (walls.HasWall(0x10)) {
                    if (GetCircleSegmentClosedIX(from, radius, move, EVec2(column, row + 1),
                                                 EVec2(column + 1, row), test, true)) {
                        found = true;
                        diagonal = true;
                        closest.AssignIfCloser(test);
                    }
                } else if (walls.HasWall(0x20)) {
                    if (GetCircleSegmentClosedIX(from, radius, move, EVec2(column, row),
                                                 EVec2(column + 1, row + 1), test, true)) {
                        found = true;
                        diagonal = true;
                        closest.AssignIfCloser(test);
                    }
                }
            }
        }
    }
    if (found) {
        if (unroutable) {
            if (last) {
                if (last->mPosition.x < 64.0f && last->mPosition.y < 64.0f)
                    FindRoutingBoundary(4, *last, m_lastHit, radius, ToEVec3(move), hit);
            } else {
                hit = from;
            }
        } else if (slide) {
            EVec2 along = closest.mNormal * Dot(Negative(move), closest.mNormal) * (1.0f - closest.mTime);
            along *= 1.01f;
            hit = Plus(to, along);
            if (diagonal)
                HandleDiagonalCollision(hit, radius);
        } else {
            hit = Plus(from, move * closest.mTime);
            if (diagonal)
                HandleDiagonalCollision(hit, radius);
        }
    }
    return found;
}

// Wii's name: whether the tile's side stops a walk to `pos`. Outside the lot it is the ground there.
bool CollisionMap::IsMoveBlocked(const EVec3 &pos, int row, int column, bool ghost, bool checkMesh,
                                 bool &unroutable, int segment)
{
    CTilePt tile(row, column, 0);
    if (GetFixedWorld()->OutOfBounds(tile))
        return true;
    if ((GetFixedWorld()->GetFlags(tile) & 0x10) && !ghost) {
        if (checkMesh) {
            bool blocked = MeshUnroutable(pos, m_lastHit);
            unroutable = blocked;
            return blocked;
        }
        return true;
    }
    if (!ghost) {
        TileWalls walls = GetFixedWorld()->GetWall(tile);
        if (walls.HasWall(segment) && !IsDoorlikeStyle(walls.GetStyle(segment)))
            return true;
    }
    return false;
}
