// The game inlines cXMTObject's constructor in ConstructObject (cXMTObject.h).
#define CXMTOBJECT_CTOR_INLINE inline
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/ObjectIterator.h"

#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjDefinition.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/Lot.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/ReconBuffer.h"
#include "engine/manager/EAnimManager.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/SlotLoader.h"
#include "game/simulator/core2/cXPortal.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/utility/BString.h"
#include "game/simulator/utility/BString2.h"
#include "game/EHouse.h"

class ESpriteRenderMan {
public:
    void RemoveMarkedSprites(); // 0x349140
};

// Named so that an empty one can be made in an expression.
typedef eastl::vector<cXObject *, eastl::allocator> ObjectVector;
typedef eastl::vector<int, eastl::allocator> FlagVector;

// This file's copies of three small functions the game inlines here.
inline CTilePt cXObject::GetCTilePt() const
{
    return CTilePt(mTileX >> 4, mTileY >> 4, mLevel);
}

inline int cXObject::GetTreeID(ObjEntryPoint entry)
{
    return mSelector->GetFnTable()->HasFunction(entry);
}

inline int cXObject::RunTreeInline(ObjEntryPoint entry, s16 a, s16 *param)
{
    int tree = GetTreeID(entry);
    if (tree != 0)
        return RunCheckTree(mSelector->mBehavior, a, tree, param);
    return 0;
}

inline int cXMTObject::IsDynamicInline()
{
    return (s16)mSelector->GetFnTable()->HasFunction(8) != 0;
}

// Wii: Load. The old objects go, the saved ones stream in, and the tile map is rebuilt from
// every object that stands on a tile and in no slot (variable 0x1A). Returns the stream's error;
// 0 is success, and only then are the missing controller objects made.
int ObjectModule::Load(iResFile *file)
{
    ObjectFolder *folder = GetObjectFolder();
    folder->FreeUnusedData();
    folder->PrepareForModuleLoad(file);
    KillAllObjects();
    ResetRelMatrixStats();
    int version;
    int error = ReconLoadObject(this, file, 0x4F626A4D, 1, &version);
    LogRelMatrixStats();
    memset(mTileObjects, 0, sizeof(mTileObjects));
    for (cXObject *object = mFirst; object != 0; object = object->GetNext()) {
        CTilePt tile = object->GetCTilePt();
        u32 x = tile.GetX();
        u32 y = tile.GetY();
        if (x < 0x40 && y < 0x40 && object->GetData(0x1a) == 0)
            SetTileObjectID(tile, object->GetID());
    }
    if (error == 0) {
        UpdateSimObjects();
        CheckIntegrity();
    }
    mRelationsDirty = 1;
    return error;
}

// Wii: killDemolishedObjects. Resource DUMP 1 lists the types whose objects go from this lot.
// They are collected first, because killing one can take others with it.
void ObjectModule::killDemolishedObjects(iResFile *file)
{
    Memory::HandleNode *node = file->GetByID(0x44554D50, 1, 0);
    eastl::vector<s16, eastl::allocator> ids(eastl::allocator("ObjectModule"));
    if (Memory::HGetSize(node)) {
        int *guids = (int *)node->mData;
        int count = (unsigned int)Memory::HGetSize(node) / sizeof(int);
        for (cXObject *object = mFirst; object != 0; object = object->GetNext()) {
            int guid = *(int *)&object->GetDef()[0xe];
            for (int i = 0; i < count; i++) {
                if (guids[i] == guid)
                    ids.push_back(object->GetID());
            }
        }
    }
    int size = ids.size();
    for (int i = 0; i < size; i++) {
        if (GetObjectFromID(ids[i]))
            KillObject(ids[i]);
    }
}

void ObjectModule::Init()
{
    if (mInitialized == 0) {
        mObjects.clear();
        memset(mSpecialObjects, 0, sizeof(mSpecialObjects));
        mSimFlags.clear();
        mInitialized = 1;
        LoadGlobalRoutingSlots();
    }
}

// Wii: LoadGlobalRoutingSlots, list 100 of the global namespace. DoCommand inlines it.
inline void ObjectModule::LoadGlobalRoutingSlotsInline()
{
    mGlobalRoutingSlots.clear();
    SlotLoader loader(sGlobNamespaceID);
    loader.Load(100, 0, &mGlobalRoutingSlots, 0, 0);
}

void ObjectModule::LoadGlobalRoutingSlots()
{
    LoadGlobalRoutingSlotsInline();
}

void ObjectModule::Destroy()
{
    if (mInitialized) {
        for (cXObject **it = mObjects.begin(); it != mObjects.end(); ++it) {
            cXObject *object = *it;
            if (object) {
                RemoveObject(object);
                delete object;
            }
        }
        for (int i = 0; i < 0x10; i++) {
            cXObject *object = mSpecialObjects[i];
            if (object) {
                RemoveObject(object);
                delete object;
            }
        }
        do {
            ObjectVector empty(eastl::allocator("ObjectModule"));
            empty.swap(mObjects);
        } while (0);
        memset(mSpecialObjects, 0, sizeof(mSpecialObjects));
        do {
            FlagVector empty(eastl::allocator("ObjectModule"));
            empty.swap(mSimFlags);
        } while (0);
        mInitialized = 0;
    }
}

// Wii: KillQueueFlush. A dynamic multi-tile object leaves its group first, so only the part
// that was queued goes.
void ObjectModule::KillQueueFlush()
{
    while (mKillQueue.size() != 0) {
        s16 id = mKillQueue[0];
        mKillQueue.erase(mKillQueue.begin());
        cXObject *object = GetObjectFromID(id);
        if (object) {
            if (object->IsMultiTile()) {
                cXMTObject *part = object->GetMTObject();
                if (part && part->IsDynamicInline())
                    part->RemoveFromDynamic();
            }
            KillObject(id);
        }
    }
}

// Wii: AddToKillQueue. A multi-tile object that isn't dynamic is queued by its first part. An
// object already queued, or inside a container that is, isn't queued again. Otherwise it is
// picked up and marked (flag 0x1000 unless everything is to be cleaned up) and its ID queued.
void ObjectModule::AddToKillQueue(s16 id, bool cleanupAll)
{
    s16 queued = id;
    cXObject *object = GetObjectFromID(id);
    if (object == 0)
        return;
    if (object->IsMultiTile()) {
        cXMTObject *part = object->GetMTObject();
        if (part == 0)
            return;
        if (!part->IsDynamicInline()) {
            object = part->GetFirstMultiTileObject();
            // Through a reference the ID is copied as a halfword (lhu), as the game does;
            // assigned directly it is sign-extended first (lh).
            s16 &ref = queued;
            ref = object->GetID();
        }
    }
    cXObject *container = object;
    while (container->GetContainerInline() != 0) {
        container = container->GetContainerInline();
        for (int i = mKillQueue.size() - 1; i >= 0; i--) {
            if (mKillQueue[i] == container->GetID())
                return;
        }
    }
    for (int i = mKillQueue.size() - 1; i >= 0; i--) {
        if (mKillQueue[i] == queued)
            return;
    }
    object->Pickup();
    object->SetMiscFlag(0x1000, !cleanupAll);
    mKillQueue.push_back(queued);
}

// Wii: ConstructObject. A single-tile object by its type (definition word 9): 2 a Sim, 8 and 9
// nothing, anything else a plain object. A multi-tile one is a portal for type 8, otherwise a
// cXMTObject joining the leader's parts.
cXObject *ObjectModule::ConstructObject(ObjSelector *selector, cXMTObject *leader)
{
    if (selector->GetDefinition()[0xa] == 0) {
        switch (selector->GetDefinition()[9]) {
        case 8:
        case 9:
            return 0;
        case 1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            return new cXObject(selector, this);
        default:
            return new cXObject(selector, this);
        case 2:
            return new cXPerson(selector, this);
        }
    }
    if (selector->GetDefinition()[9] == 8)
        return new cXPortal(selector, leader, this);
    return new cXMTObject(selector, leader, this);
}

// Wii: DoCommand. Nonzero for the four commands the module takes: 0x8D, an object's room has
// new lighting; 0x94, wall adjacencies; 0x97, UpdateSimObjects; 0x9A, the global routing slots
// load again.
int ObjectModule::DoCommand(s16 command, int arg)
{
    switch (command) {
    case 0x9A:
        LoadGlobalRoutingSlotsInline();
        break;
    case 0x97:
        UpdateSimObjects();
        break;
    case 0x8D: {
        cXObject *object = GetObjectFromID(arg);
        if (object && object->GetRoom() != 0xFFFB)
            GetRoomManager()->RoomLightingChanged(object->GetRoom());
        break;
    }
    case 0x94:
        UpdateWallAdjacencies();
        break;
    default:
        return 0;
    }
    return 1;
}

// Wii: UpdateRooms. Finds the room of every object on a level, or of all for 0, and then runs
// their entry 7 trees.
void ObjectModule::UpdateRooms(int level)
{
    cXObject *object;
    for (object = mFirst; object != 0; object = object->GetNext()) {
        if (object->mLevel == 0)
            object->mLevel = 1;
        if (level == 0 || object->mLevel == level) {
            int own = object->mLevel;
            object->SetData(0x1d, GetFixedWorld()->ResolveRoomID(object->GetLocationRef(), own));
            if (object->mDef[9] == 2) {
                cXPerson *person = object->GetPerson();
                if (person)
                    person->UpdateCurrentRoom();
            }
        }
    }
    for (object = mFirst; object != 0; object = object->GetNext()) {
        if (level == 0 || object->mLevel == level)
            object->RunTreeInline((ObjEntryPoint)7, 0, 0);
    }
}

// Wii: KillAllObjects. Every object's entry 0x11 tree runs first, while all of them still exist.
int ObjectModule::KillAllObjects()
{
    mKillingAll = 1;
    if (cXObject::sCameraAnimPending) {
        _animman.DelRefAsync(cXObject::sCameraAnimPending, (EResourceManager::DelRefMode)1);
        cXObject::sCameraAnimPending = 0;
    }
    for (cXObject *object = mFirst; object != 0; object = object->GetNext())
        object->RunTreeInline((ObjEntryPoint)0x11, 0, 0);
    mDeletingAll = 1;
    while (GetFirst())
        KillObject(GetFirst()->GetID());
    mDeletingAll = 0;
    do {
        (ObjectVector(eastl::allocator("ObjectModule"))).swap(mObjects);
    } while (0);
    memset(mSpecialObjects, 0, sizeof(mSpecialObjects));
    do {
        FlagVector().swap(mSimFlags);
    } while (0);
    if (_globals.mSpriteRenderMan)
        _globals.mSpriteRenderMan->RemoveMarkedSprites();
    PassiveInfluenceSystem *influence = GetSimulator()->mPassiveInfluence;
    if (influence)
        influence->FlushSystem();
    mKillingAll = 0;
    return 0;
}

// Wii: KillObjectsOutsideBounds. Objects out of the world, at (-1, -1), stay. Killing one part
// of a multi-tile object kills the rest, so the next object is the first that isn't one of them.
int ObjectModule::KillObjectsOutsideBounds(int x, int y, int x2, int y2)
{
    cXObject *object = mFirst;
    while (object) {
        CTilePt tile = object->GetCTilePt();
        cXObject *next = object->GetNext();
        if (tile.GetX() != -1 || tile.GetY() != -1) {
            bool outside = false;
            if (tile.GetX() < x + 1 || tile.GetX() >= x2 - 1 || tile.GetY() < y + 1
                || tile.GetY() >= y2 - 1)
                outside = true;
            if (outside) {
                if (object->IsMultiTile()) {
                    cXMTObject *leader = object->GetMTObject()->mFirstPart;
                    while (next && next->IsMultiTile()
                           && (leader == next || leader == next->GetMTObject()->mFirstPart))
                        next = next->GetNext();
                }
                KillObject(object->GetID());
            }
        }
        object = next;
    }
    return 0;
}

// Wii: UpdateSimObjects. Controller types (definition type 7) with definition word 0x2A set have
// exactly one object each: spares are killed, missing ones made out of the world.
void ObjectModule::UpdateSimObjects()
{
    eastl::vector<cXObject *, eastl::allocator> objects(eastl::allocator("ObjectModule"));
    for (cXObject *object = mFirst; object != 0; object = object->GetNext()) {
        if (object->GetDef()[0x2a])
            objects.push_back(object);
    }
    ObjSelector *selector = 0;
    while ((selector = GetObjectFolder()->GetNextSelector(selector)) != 0) {
        if (selector->GetDefinition()[9] == 7) {
            s16 *def = selector->GetDefinition();
        again:
            if (def[0x2a]) {
                s16 found = 0;
                for (cXObject **it = objects.begin(); it != objects.end(); ++it) {
                    if ((*it)->GetSelector() == selector) {
                        if (found) {
                            KillObject((*it)->GetID());
                            objects.erase(it);
                            goto again;
                        }
                        found = (*it)->GetID();
                    }
                }
                if (found == 0)
                    MakeNewOutOfWorldObject(selector, 0);
            }
        }
    }
}

void ObjectModule::PostLoad(iResFile *file, int version, Globs::TransitionType type)
{
    for (cXObject *object = mFirst; object != 0; object = object->GetNext())
        object->PostLoad(version, type);
    killDemolishedObjects(file);
    KillQueueFlush();
}

// Wii: SelectPlayerSims, the Sim chosen before the lot loaded, or nobody.
void ObjectModule::SelectPlayerSims()
{
    cXPerson *person = 0;
    int id = _gd.GetInitialSimSelection();
    if (id) {
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByIDJoined(id);
        if (neighbor) {
            int guid = neighbor->GetGUIDInline();
            person = GetObjectModule()->GetPersonByGUID(guid);
        }
    }
    _globals.SetSelectedPerson(person);
}

inline void ObjectModule::DoReconObjectInline(ReconBuffer *buffer, cXObject **object)
{
    s16 id;
    if (!buffer->IsReading())
        id = *object ? (*object)->GetID() : 0;
    buffer->Recon16(&id, 1);
    if (buffer->IsReading())
        *object = GetObjectFromID(id);
}

// Wii: DoReconObject. A pointer to an object is saved as its ID.
void ObjectModule::DoReconObject(ReconBuffer *buffer, cXObject **object)
{
    DoReconObjectInline(buffer, object);
}

// Wii's name. Every object with its selector, then what each one saves of itself. Objects that
// were saved as the type with GUID 0xB54AF253 are killed after a load.
void ObjectModule::DoStream(ReconBuffer *buffer, int version)
{
    cXObject *object;
    if (version >= 0x2f) {
        bool compressed = true;
        buffer->ReconBool(&compressed);
        if (compressed)
            buffer->EnableCompression();
        ObjSelector *placeholder = GetObjectFolder()->GetSelectorByGUIDInline(0x7fd96b54);
        if (!buffer->IsReading()) {
            for (object = mFirst; object; object = object->GetNext()) {
                s16 id = object->GetID();
                buffer->Recon16(&id, 1);
                ObjSelector *selector = object->GetSelector();
                GetObjectFolder()->ReconSelector(&selector, buffer, true, version);
            }
            s16 end = 0;
            buffer->Recon16(&end, 1);
        } else {
            s16 id;
            buffer->Recon16(&id, 1);
            while (id) {
                ObjSelector *selector;
                GetObjectFolder()->ReconSelector(&selector, buffer, true, version);
                if (selector && ((ObjDefinition *)selector->GetDefinition())->mType == 9)
                    selector = GetObjectFolder()->GetSelectorByGUIDInline(0xb54af253);
                AddObject(ConstructObject(selector, 0), id, true);
                buffer->Recon16(&id, 1);
            }
        }
        buffer->ReconMark();

        for (object = mFirst; object; object = object->GetNext()) {
            ObjSelector *selector = object->GetSelector();
            bool replaced = selector == placeholder || ((ObjDefinition *)selector->GetDefinition())->mGUID == (int)0xb54af253;
            if (buffer->IsReading()) {
                object->Initialize();
                object->ReconStream(buffer, version, replaced);
                object->SetMiscFlag(0x80, true);
            } else {
                object->ReconStream(buffer, version, replaced);
            }
            if (version >= 0x36) {
                buffer->ReconInt(&mSimFlags[object->GetID() - 1], 1);
                if (version < 0x39) {
                    mSimFlags[object->GetID() - 1] &= 0xffff;
                    mSimFlags[object->GetID() - 1] |= 0x10000;
                }
            }
            if (buffer->IsReading())
                buffer->ReadToNextMark();
            buffer->ReconMark();
        }
        for (object = mFirst; object; object = object->GetNext())
            Globs::pEORGlobals->AllocInstance(object);
    }

    DoReconObjectInline(buffer, &mTutorialObject);
    if (version >= 0x34) {
        int count = mModeBlockers.size();
        buffer->ReconInt(&count, 1);
        mModeBlockers.resize(count);
        for (u32 i = 0; i < mModeBlockers.size(); i++)
            DoReconObjectInline(buffer, &mModeBlockers[i]);
        if (version < 0x40) {
            BString name;
            buffer->ReconString(name);
        } else {
            buffer->ReconString(cXObject::sLastUserTypedName);
        }
    }

    cXObject *lost = mFirst;
    while (lost) {
        if (((ObjDefinition *)lost->GetSelector()->GetDefinition())->mGUID == (int)0xb54af253) {
            KillObject(lost->GetID());
            lost = mFirst;
        } else {
            lost = lost->GetNext();
        }
    }

    PassiveInfluenceSystem *influence = GetSimulator()->GetPassiveInfluenceSystem();
    if (influence) {
        for (object = mFirst; object; object = object->GetNext()) {
            if (object->IsInWorld())
                influence->MoveObjectInWorld(object);
        }
    }
}

void ObjectModule::DoReconPerson(ReconBuffer *buffer, cXPerson **person)
{
    cXObject *object = (cXObject *)*person;
    DoReconObjectInline(buffer, &object);
    if (buffer->IsReading()) {
        if (object)
            *person = object->GetPerson();
        else
            *person = 0;
    }
}

cXPerson *ObjectModule::GetPersonByGUID(int guid)
{
    for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it) {
        if (((cXObject *)*it)->GetSelector()->GetGUID() == guid)
            return *it;
    }
    return 0;
}

// Wii: PostSim, after every simulator tick: the kill queue empties, and somebody is selected.
int ObjectModule::PostSim(bool a)
{
    if (!a) {
        KillQueueFlush();
        if (mRelationsDirty && GetSimulator()->mTicks % 0x28 == 0)
            mRelationsDirty = 0;
    }
    if (GetSelectedPerson() == 0)
        AdvanceSelectedPerson();
    return 0;
}

void ObjectModule::DayChanged()
{
    for (cXObject *object = mFirst; object != 0; object = object->GetNext()) {
        object->UpdateAge();
        object->ApplyDepreciation();
    }
}

// Wii: UpdateInteractionInfluences. The influence map is rebuilt from everything but Sims.
void ObjectModule::UpdateInteractionInfluences()
{
    InfluenceMap *map = GetFixedWorld()->mInfluenceMap;
    map->RemoveAll();
    for (cXObject *object = mFirst; object != 0; object = object->GetNext()) {
        if (!object->IsPersonBool())
            map->AddObjectToMap(object);
    }
}

bool ObjectModule::IsFamilyMemberAwakeAndVisible()
{
    for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it) {
        if (!(*it)->IsSleeping() && ((cXObject *)*it)->IsInWorld() && !(*it)->IsPet()
            && (*it)->IsSelectableByPlayer())
            return true;
    }
    return false;
}

// Wii: EnableBuyAndBuild. The object no longer blocks buy and build mode.
void ObjectModule::EnableBuyAndBuild(cXObject *object)
{
    for (cXObject **it = mModeBlockers.begin(); it != mModeBlockers.end(); ++it) {
        if (*it == object) {
            mModeBlockers.erase(it);
            return;
        }
    }
}

void ObjectModule::ClearAwarenessOfObject(cXObject *object)
{
    for (cXPerson **it = mPeople.begin(); it != mPeople.end(); ++it) {
        cXPerson *person = ((cXObject *)*it)->GetPerson();
        if (person)
            person->SetAwareOfObjectKilled(object);
    }
}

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
        s16 tree = behavior->GetTreeIDByName(treeName);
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

inline void cXObject::ExtractContainedSimsInline()
{
    for (int i = 0; i < CountObjectSlots(); i++) {
        cXObject *object = GetContainedObject(i);
        if (object != 0) {
            if (object->IsPerson())
                object->GetPerson()->Cleanup(0);
            else
                object->ExtractContainedSims();
        }
    }
}

// Wii: KillObject. Every part of a multi-tile object is marked and gives up the Sims it holds,
// then the object is picked up. Walls, doors and windows (types 8, 14 and 5) redo the room
// styles and the wall posts, and an object with data 7 set tells every commander (0x8E) which
// room it left.
void ObjectModule::KillObject(s16 id)
{
    cXObject *object = GetObjectFromID(id);
    if (object == 0)
        return;
    object->SetBeingKilled(true);
    int notify = object->GetData(7) != 0;
    s16 room = object->GetRoom();
    if (object->IsMultiTile()) {
        // Two statements: the game copies GetMTObject's result before it reads the first part.
        cXMTObject *part = object->GetMTObject();
        part = part->GetFirstMultiTileObject();
        do {
            part->SetBeingKilled(true);
            part->ExtractContainedSimsInline();
            part = part->GetNextMultiTileObject();
        } while (part);
    } else {
        object->ExtractContainedSimsInline();
    }
    object->Pickup();
    if (!mDeletingAll && (object->GetDef()[0x5b] & 6) && _globals.mHouse)
        _globals.mHouse->ReCalcHouse();
    if (!mKillingAll && _globals.mHouse) {
        s16 type = object->GetType();
        if (type == 8 || type == 0xe || type == 5) {
            GetFixedWorld()->UpdateRoomStyles();
            _globals.mHouse->GetRLevel()->UpdateWallPosts(object);
        }
    }
    KillOutOfWorldObject(id, false);
    if (notify && !mDeletingAll)
        GlobalDispatchInline(0x8e, room);
}

// Wii: collectResInfoForSel (game/unity), the data sets a selector's object needs.
void collectResInfoForSel(ObjSelector *selector, eastl::vector<u32, eastl::allocator> &guids);

// Wii: Save. Each object prepares itself, and those whose definition asks for it mark their
// first data set as used by this lot; then the module streams as 'ObjM' and the file's 'DUMP'
// resource is taken out.
int ObjectModule::Save(iResFile *file)
{
    int version = GetSaveFileVersion();
    gObjectFolder->PrepareForModuleSave(file);
    int lot = _globals.mHouse->GetLotNum();
    GetNeighborhood()->ResetFlagsForLot(lot);
    for (cXObject *object = mFirst; object; object = object->GetNext()) {
        object->PreSave();
        ObjSelector *selector = object->GetSelector();
        if (((int *)selector->GetDefinition())[0x30]) {
            // From a temporary allocator, which takes the game's 16-byte stack slot.
            eastl::vector<u32, eastl::allocator> guids(static_cast<const eastl::allocator &>(eastl::allocator()));
            guids.reserve(1);
            collectResInfoForSel(selector, guids);
            GetNeighborhood()->FlagDatasetForLot(guids[0], lot, true);
        }
    }
    ResetRelMatrixStats();
    int result = ReconSaveObject(this, file, 0x4F626A4D, 1, version);
    LogRelMatrixStats();
    StackString<64> name;
    file->Add(0, 0x44554D50, 1, name, true);
    return result;
}

// The selector whose GUID it is, then the first object made from that selector.
cXObject *ObjectModule::GetObjectByGUID(int guid)
{
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUIDInline(guid);
    cXObject **end = mObjects.end();
    for (cXObject **it = mObjects.begin(); it != end && it; ++it) {
        if (*it && (*it)->GetSelector() == selector)
            return *it;
    }
    for (int i = 0; i < 0x10; i++) {
        if (mSpecialObjects[i] && mSpecialObjects[i]->GetSelector() == selector)
            return mSpecialObjects[i];
    }
    return 0;
}

#ifdef NON_MATCHING
// Wii's name. Puts a new fire (an object of `selector`) in the middle of the object's tile, unless
// one burns there. 0 when it couldn't. The logic is complete: 114 words like the game's, 3 of them
// different. The loop's first test uses v1 for v0, and the test of `id` branches to the shared
// `return 0` instead of over it. Tried: the null checks as one test or two, five loop forms, the
// iterator inside and outside the loop, `id` as an int, and four orders of the ending.
// An empty asm statement before that `return 0` gives the game's code, so something the compiler
// drops later stood there; 24 more spellings of the test didn't find it.
int StartFireAtObjectLoc(cXObject *object, ObjSelector *selector)
{
    if (!object)
        return 0;
    if (!selector)
        return 0;
    for (ObjectIterator it(CTilePt(object->mTileX >> 4, object->mTileY >> 4, object->mLevel),
             ObjectIterator::kAll);
         *it; ++it) {
        if ((*it)->GetSelector() == selector)
            return 0;
    }
    s16 id = GetObjectModule()->MakeNewOutOfWorldObject(selector, 0);
    if (!id)
        return 0;
    cXObject *fire = GetObjectModule()->GetObjectFromIDInline(id);
    FTilePt tile = object->GetLocationRef();
    tile.CenterOnTile();
    if (fire->CanPlace(tile, object->mLevel, 0, 0)) {
        fire->Place(tile, object->mLevel, 0, 0);
        return 1;
    }
    GetObjectModule()->KillObject(id);
    return 0;
}
#endif
