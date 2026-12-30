// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core2/ObjTestSim.h"

// Wii's name. Adds what the Sim could do with the object on its own to the list. Only the first part
// of a multi-tile object is asked, and an object on a tile with flag 0x40 only with force.
void cXPerson::GatherInteractions(cXObject *object, InteractionList &list, ObjTestSim &sim, bool force)
{
    if (!mModule->GetSimFlag(object->GetID(), ObjectModule::kSimFlagAutonomous))
        return;
    if (object->GetData(0x19) > 0)
        return;
    if (object->IsMultiTile() && object->mDef[8] >= 0) {
        if (!object->GetMTObject()->IsDynamic())
            return;
        if (object != object->GetMTObject()->GetFirstMultiTileObject())
            return;
    }
    cFixedWorld *world = GetFixedWorld();
    CTilePt tile = object->GetCTilePt();
    if (!force && !world->OutOfBounds(tile) && ((world->GetFlags(tile) >> 6) & 1))
        return;
    sim.SetStackObjectInline(object);
    sim.AppendInteractionsForAuto(list);
}
