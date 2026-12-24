#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/cXObject.h"

EVec3 IsoToWorld(const FTilePt &tile, const f32 &z); // 0x262170

// Wii's name. Adds a tile's objects to the room's counts: people, lights and what each object adds
// to the room's score.
void Room::CollectObjectStats(ObjectIterator it)
{
    while (!it.finished()) {
        cXObject *object = *it;
        field_0x5c[0]++;
        switch (object->GetData(0x3b)) {
        case 4:
            field_0x5c[6]++;
            break;
        case 5:
        case 6:
        case 7:
            field_0x5c[7]++;
            break;
        case 8:
            break;
        }
        if (object->GetType() == 2)
            field_0xa8++;
        if (((u16)object->GetData(0x28) >> 10) & 1) { // Wii: CanContributeLight
            if (object->GetType() != 8)
                field_0xa4++;
            int light = object->GetData(0x33); // Wii: GetLightingContribution
            if (light) {
                if (object->GetType() == 8)
                    field_0x5c[1] += light;
                else
                    field_0x5c[2] += light;
                if (object->GetData(0x10) == 1) { // Wii: GetObjectLightSource
                    FTilePt location = object->GetLocationRef();
                    EVec3 world = IsoToWorld(location, 0.0f);
                    world.y += 5.0f;
                    field_0x1c.push_back(world);
                }
            }
        }
        field_0x5c[3] += object->GetData(0x27);
        int score = object->GetData(7);
        field_0x5c[4] += score;
        if (score >= 0)
            field_0x5c[5]++;
        ++it;
    }
}
