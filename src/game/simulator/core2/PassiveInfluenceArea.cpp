// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"
#include "game/simulator/core2/PassiveInfluenceObject.h"

#define ON_MAP(x, y) ((x) >= 0 && (x) < mXSize && (y) >= 0 && (y) < mYSize)

// Works out the tiles an item reaches from its object's tile, the shape and distance of its
// influence and the way it faces. Shape 4 is a square one step ahead that stays in the room.
void PassiveInfluenceMap::CalculateAffectedArea(PassiveInfluenceItem *item)
{
    cFixedWorld *world = GetFixedWorld();
    CTilePt tile;
    int angles[8] = { 270, 315, 0, 45, 90, 135, 180, 225 };
    item->GetTileVector()->clear();
    cXObject *object = item->GetObject();
    int x = object->mTileX / 16;
    int y = object->mTileY / 16;
    if (!ON_MAP(x, y))
        return;
    u8 shape = 5;
    int distance = 0;
    int angle = 0;
    s16 direction;
    if (item->GetType() == 0) {
        direction = object->GetData(1);
        angle = angles[direction & 7];
        distance = ((PassiveInfluenceObject *)item)->mDistance;
        shape = ((PassiveInfluenceObject *)item)->mShape;
    } else if (item->GetType() == 1) {
        direction = object->GetData(1);
        angle = angles[direction & 7];
        distance = ((PassiveInfluenceObject *)item)->mDistance;
        shape = ((PassiveInfluenceObject *)item)->mShape;
    }
    switch (shape) {
    case 0:
        FilledArc(1, distance, angle, x, y, item);
        break;
    case 1:
        FilledArc(2, distance, angle, x, y, item);
        break;
    case 2:
        FilledArc(3, distance, angle, x, y, item);
        break;
    case 3:
        FilledArc(6, distance, 0, x, y, item);
        break;
    case 4: {
        int facing = object->GetData(1);
        int dx = 0;
        int dy = 0;
        OffsetCoordsInDirection(facing, dx, dy);
        int half = (distance + 1) / 2;
        int centreY = y + dy * half;
        int centreX = x + dx * half;
        for (int i = centreX - half; i <= centreX + half; i++) {
            for (int j = centreY - half; j <= centreY + half; j++) {
                if (ON_MAP(i, j)) {
                    tile.Set(i, j);
                    if ((u16)object->GetData(0x1d) == world->GetRoom(tile)) {
                        PassiveInfluenceTileVector *tiles = item->GetTileVector();
                        TilePt reached;
                        reached.field_0x0 = i;
                        reached.field_0x4 = j;
                        tiles->push_back(reached);
                    }
                }
            }
        }
        break;
    }
    }
}
