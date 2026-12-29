#include "game/simulator/core/cXObject.h"

#include "common/EGlobal.h"
#include "common/EVec3.h"
#include "game/GameData.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"

EMat4 ObjectRotationTf(int direction);                                     // 0x2622F8
EVec3 IsoFracsToWorld(const f32 &x, const f32 &y, const f32 &z);           // 0x2620E8
FTilePt WorldToIso(const EVec3 &world);                                    // 0x262200

// Moves an object and what stands in its slots. The influence map, the rooms' trees (command
// 0x8E, for the room left and the one entered) and the passive influence system follow. Nothing
// a Sim carries goes on the influence map.
void cXObject::SetLocation(const FTilePt &tile, int level)
{
    FTilePt old(GetLocationRef());
    if (!IsPerson())
        GetFixedWorld()->mInfluenceMap->RemoveObjectFromMap(this);
    GetLocationRef().Set(tile);
    SetLevel(level);

    int carried = IsPerson();
    cXObject *container = GetContainerInline();
    while (!carried && container) {
        carried = container->IsPerson();
        container = container->GetContainerInline();
    }
    if (!carried)
        GetFixedWorld()->mInfluenceMap->AddObjectToMap(this);
    ComputeRect(GetLocationRef(), &mRect);

    s16 room = GetFixedWorld()->ResolveRoomID(tile, level);
    s16 oldRoom = GetData(0x1d);
    SetData(0x1d, room);
    if (oldRoom != room && GetData(7) != 0) {
        GlobalDispatchInline(0x8e, oldRoom);
        GlobalDispatchInline(0x8e, room);
    }

    int count = CountObjectSlots();
    for (int i = 0; i < count; i++) {
        cXObject *object = GetContainedObject(i);
        if (!object)
            continue;
        ObjectSlot *slot = GetObjectSlot(i);
        if (slot) {
            EMat4 rotation = ObjectRotationTf(mVars[1]);
            FTilePt spot = WorldToIso(
                rotation * IsoFracsToWorld(slot->GetXOffset(), slot->GetYOffset(), 0.0f));
            spot += tile;
            object->SetLocation(spot, level);
        } else {
            object->SetLocation(tile, level);
        }
    }

    if (old != GetLocationRef()) {
        if (mTileX < 0 && mTileY < 0 && _gd.mHudTarget)
            _gd.mHudTarget->NotifyMenuRemoveObj(this);
        GetSimulator()->GetPassiveInfluenceSystem()->MoveObjectInWorld(this);
    }
}
