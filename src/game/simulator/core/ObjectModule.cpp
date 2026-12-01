#include "game/simulator/core/ObjectModule.h"

#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/Lot.h"
#include "game/GameData.h"
#include "common/EGlobal.h"

// Wii: cXPortal::DirtyAllRoutes, a static. No header declares cXPortal's members yet.
class cXPortal {
public:
    static void DirtyAllRoutes(ObjectModule *module); // 0x1DE718
};

// Wii: BroadcastMessage. Every object that has a tree by this name runs it for one tick, with
// the int as its first parameter.
void ObjectModule::BroadcastMessage(const char *treeName, int param)
{
    s16 params[4];
    params[0] = param;
    params[1] = 0;
    params[2] = 0;
    params[3] = 0;
    for (cXObject *object = mFirst; object != 0; object = object->mNext) {
        Behavior *behavior = object->mSelector->mBehavior;
        s16 tree = behavior->GetTreeIDByNameFast(treeName);
        if (tree)
            object->RunOneTickTree(behavior, 0, tree, params);
    }
}

// Wii: UpdateWallAdjacencies, with cXObject::RequiresWallAdjacency inlined.
void ObjectModule::UpdateWallAdjacencies()
{
    for (cXObject *object = mFirst; object != 0; object = object->mNext) {
        if (object->GetFnTableOutOfLine()->HasFunction(kObjEntryWallAdjacency))
            object->UpdateWallAdjacency();
    }
}

void ObjectModule::InvalidateAllRoutes()
{
    for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it)
        (*it)->InvalidateRoutes();
    cXPortal::DirtyAllRoutes(this);
}

// Wii: IsSelectionSwitchingAllowed. Not before a neighbourhood exists; always in author mode;
// otherwise from the simulator's twentieth tick.
bool ObjectModule::IsSelectionSwitchingAllowed()
{
    if (!GetNeighborhood())
        return false;
    if (_gd.IsAuthorMode())
        return true;
    if (!GetSimulator() || GetSimulator()->mTicks < 0x14)
        return false;
    return true;
}

#ifdef NON_MATCHING
// The compiler's output has the game's instructions (bnel to the next object, j $31 with
// li 1, then bnez back to the loop and the shared return 0), but the loop closes with a
// branch in reorder mode, which tools/asm_filter.py refuses ("a short loop ends in a branch
// outside .set noreorder"). The game's loop is that branch plus the assembler's implicit
// nop, the same case as cXObject::Simulate's sprite-slot loop in HANDOFF; it waits for the
// filter question, not for a source change.
bool ObjectModule::IsValidObject(const cXObject *object)
{
    for (cXObject *it = mFirst; it != 0; it = it->mNext) {
        if (it == object)
            return true;
    }
    return false;
}
#endif

void ObjectModule::AdvanceSelectedPerson()
{
    Globs::pEORGlobals->AdvanceSelectedPerson();
}

cXPerson *ObjectModule::GetSelectedPerson()
{
    return Globs::pEORGlobals->GetSelectedPerson();
}

// Wii: ClearIdleStatus. A Sim whose main tree is sleeping in primitive 0 gets its idle status
// back as the sleep's first parameter, then the status is reset to -2.
void ObjectModule::ClearIdleStatus(int id)
{
    cXObject *object = GetObjectFromID(id);
    if (object) {
        StackElem *elem = object->GetMainSimElem();
        if (elem) {
            BehaviorNode node;
            if (elem->mBehavior->GetNodeInline(elem->GetTreeID(), elem->mNodeIndex, &node)
                && node.GetPrimCode() == 0) {
                s16 status = GetIdleStatus(id);
                if (status >= 0)
                    *elem->GetParams() = status;
            }
        }
    }
    SetIdleStatus(id, -2);
}

// Wii: CreateNeighbor. Makes the neighbour's object out of the world and calls its second
// virtual, which TreeSim.h has as GetPerson; the result is dropped in both builds.
void ObjectModule::CreateNeighbor(Neighbor *neighbor)
{
    s16 id = MakeNewOutOfWorldObject(neighbor->mSelector, 0);
    GetObjectFromIDInline(id)->GetPerson();
}

// The out-of-line copy of GetNumObjects.
int ObjectModule::GetNumObjectsOutOfLine()
{
    int special = 0;
    for (int i = 0; i < 0x10; i++) {
        if (mSpecialObjects[i])
            special++;
    }
    return mObjects.size() + special;
}

// Wii: GetNextPerson. The Sim after the one with this ID, the first for 0, and 0 after the
// last or when the ID isn't found.
cXPerson *ObjectModule::GetNextPerson(u16 id)
{
    if (mPeople.size() == 0)
        return 0;
    if (id == 0)
        return mPeople[0];
    for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it) {
        if (((cXObject *)*it)->mID == id) {
            ++it;
            if (it == mPeople.end())
                return 0;
            return *it;
        }
    }
    return 0;
}

// Wii: ObjectModule::CleanupPeople. Every Sim but the object itself forgets it (cXObject's
// Cleanup virtual at +0xE0). Also inlined in GenericSimCall 0xD.
void ObjectModule::CleanupPeople(cXObject *object)
{
    for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it) {
        if ((cXObject *)*it != object)
            (*it)->Cleanup(object);
    }
}

void ObjectModule::SetSimFlag(int id, SimFlag flag, bool set)
{
    mSimFlags[id - 1] &= ~(flag << 16);
    if (set)
        mSimFlags[id - 1] |= flag << 16;
}

bool ObjectModule::GetSimFlag(int id, SimFlag flag)
{
    return (mSimFlags[id - 1] & (flag << 16)) != 0;
}

int ObjectModule::GetIdleStatus(int id)
{
    return (s16)mSimFlags[id - 1];
}

void ObjectModule::SetIdleStatus(int id, int status)
{
    mSimFlags[id - 1] &= 0xffff0000;
    mSimFlags[id - 1] |= (u16)status;
}

cXObject *ObjectModule::GetObjectFromID(int id)
{
    if (id <= 0 || (int)mObjects.size() < id)
        return 0;
    return mObjects[id - 1];
}

// The out-of-line copy of the inline in cXObjectPrims.cpp.
s16 ObjectModule::GetTileObjectID(const CTilePt &tile)
{
    int x = tile.GetX();
    int y = tile.GetY();
    if (x >= 0x40 || y >= 0x40 || x < 0 || y < 0)
        return 0;
    return mTileObjects[y][x];
}

// Unsigned compares here, where GetTileObjectID tests each sign: the Wii has cmplwi too.
void ObjectModule::SetTileObjectID(const CTilePt &tile, s16 id)
{
    u32 x = tile.GetX();
    u32 y = tile.GetY();
    if (x < 0x40 && y < 0x40)
        mTileObjects[y][x] = id;
}
