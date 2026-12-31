// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/PassiveInfluenceMap.h"

#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"

extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

// Wii's name. One row of the filled arc: the tiles from x0 to x1 that are in the item's room.
void PassiveInfluenceMap::FilledArc_Line(int x0, int x1, int y, PassiveInfluenceItem *item)
{
    cFixedWorld *world = GetFixedWorld();
    cXObject *object = item->GetObject();
    CTilePt tile;
    if (y < 0 || y >= mYSize)
        return;
    if (x1 < 0 || x0 >= mXSize)
        return;
    if (x0 < 0)
        x0 = 0;
    if (x1 >= mXSize)
        x1 = mXSize - 1;
    if (x0 > x1)
        return;
    for (int x = x0; x <= x1; x++) {
        tile.Set(x, y);
        if (object->GetRoom() == world->GetRoom(tile)) {
            PassiveInfluenceTileVector *tiles = item->GetTileVector();
            TilePt covered;
            covered.field_0x0 = x;
            covered.field_0x4 = y;
            tiles->push_back(covered);
        }
    }
}

// Wii's name.
struct vert2 {
    f32 mX; // 0x0
    f32 mY; // 0x4
};

// Wii's name, inlined on PS2. The corners of the arc: the tile's middle for one or two eighths, then a point
// for each 60 degrees.
static inline void FilledArc_Polygon(int eighths, int distance, int angle, int x, int y, int *count, vert2 *corners)
{
    int corner = 0;
    int steps = 0;
    if (angle >= 360)
        angle %= 360;
    angle += eighths * 30;
    if (eighths < 3) {
        corners[0].mX = x + 0.5f;
        corners[0].mY = y + 0.5f;
        corner = 1;
    }
    switch (eighths) {
    case 1:
        steps = 2;
        break;
    case 2:
        steps = 3;
        break;
    case 3:
        steps = 4;
        break;
    case 6:
        steps = 6;
        break;
    }
    for (; steps; steps--) {
        f32 radians = angle;
        radians *= 3.14159f / 180.0f;
        f32 radius = distance;
        corners[corner].mX = radius * cosf(radians) + x + 0.5f;
        radius *= sinf(radians);
        corners[corner].mY = radius + y + 0.5f;
        corner++;
        angle -= 60;
    }
    *count = corner;
}

// The next corner round the polygon, and the one before. The match needs both as macros.
#define NEXT_CORNER(from, to, count)                                                                         \
    do {                                                                                                     \
        from = to;                                                                                           \
        to = from + 1;                                                                                       \
        if (to == count)                                                                                     \
            to = 0;                                                                                          \
    } while (0)
#define PREVIOUS_CORNER(from, to, count)                                                                     \
    do {                                                                                                     \
        from = to;                                                                                           \
        to = from - 1;                                                                                       \
        if (to < 0)                                                                                          \
            to = count - 1;                                                                                  \
    } while (0)

// Wii's name. Fills the polygon a row at a time from its lowest corner, walking up both of its sides.
// The two do { } while (0) are needed for the match too: the game aligns the code after them as a loop's.
void PassiveInfluenceMap::FilledArc(int eighths, int distance, int angle, int x, int y, PassiveInfluenceItem *item)
{
    f32 right = 0.0f;
    f32 rightStep = 0.0f;
    f32 left = 0.0f;
    f32 leftStep = 0.0f;
    vert2 corners[6];
    int count;
    FilledArc_Polygon(eighths, distance, angle, x, y, &count, corners);
    if (distance <= 0) {
        FilledArc_Line(x, x, y, item);
        return;
    }
    int from = 0;
    for (int i = 1; i < count; i++) {
        if (corners[i].mY < corners[from].mY)
            from = i;
    }
    int leftFrom = from;
    int leftTo = leftFrom;
    int to = leftFrom;
    int row = (int)corners[leftFrom].mY;
    for (;;) {
        do {
            if (row == (int)corners[to].mY) {
            nextRight:
                NEXT_CORNER(from, to, count);
                if (to == leftFrom) {
                    FilledArc_Line((int)right, (int)left, row, item);
                    return;
                }
                if (row == (int)corners[to].mY)
                    goto nextRight;
                right = corners[from].mX;
                rightStep = (corners[to].mX - right) / (corners[to].mY - corners[from].mY);
            }
        } while (0);
        do {
            if (row == (int)corners[leftTo].mY) {
            nextLeft:
                PREVIOUS_CORNER(leftFrom, leftTo, count);
                if (leftTo == from) {
                    FilledArc_Line((int)right, (int)left, row, item);
                    return;
                }
                if (row == (int)corners[leftTo].mY)
                    goto nextLeft;
                left = corners[leftFrom].mX;
                leftStep = (corners[leftTo].mX - left) / (corners[leftTo].mY - corners[leftFrom].mY);
            }
        } while (0);
        FilledArc_Line((int)right, (int)left, row, item);
        right += rightStep;
        left += leftStep;
        row++;
    }
}
