#define CTILEPT_DECLARE_ONLY
#ifdef NON_MATCHING // CountObjects
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "common/eastl.h"
#include "game/ModelDat.h"
#include "game/ui/targets/tsc6/KFTTarget.h"
#endif
#include "base/core/ENodeList.h"
#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/interactor/Interactor.h"
#include "engine/resource/ERModel.h"
#include "game/animation/SAnimator2.h"
#include "game/level/EIPointLight.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ObjFnTable.h"
#include "common/Vector.h"
#include "game/ISimsObjectModel.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/CTilePt.h"

// Wii's names: which room and group an object's instance is in, and whether it is hidden.
void ThisSide(u32 data, bool reset, s16 &id, s16 &sub);  // 0x34C698
void OtherSide(u32 data, bool reset, s16 &id, s16 &sub); // 0x34C620
bool Hidden(u32 data);                                   // 0x34C718

EIObjectMan::EIObjectMan(EHouse *house)
{
    mHouse = house;
}

// Empty on the Wii too: mTree's destructor, then mHandleGenerator's.
EIObjectMan::~EIObjectMan()
{
}

// 0 is the interaction highlights, 1 another pair; anything else changes nothing.
void EIObjectMan::TurnOffAllHighlights(u32 which)
{
    u32 bits = 0;
    switch (which) {
    case 0:
        bits = 5;
        break;
    case 1:
        bits = 0x28;
        break;
    }
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext)
        ((ISimInstance *)node->mValue)->mFlags &= ~bits;
}

void EIObjectMan::GetObjects(ENodeList &list)
{
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext)
        list.AddTail(node->mValue);
}

void EIObjectMan::PostLoad()
{
    ReOrientHouse(false);
}

void EIObjectMan::ReOrientHouse(bool)
{
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext) {
        ISimInstance *instance = (ISimInstance *)node->mValue;
        if (!instance->GetIsPerson())
            instance->SetObjOrient();
    }
}

// Each instance leaves the level, then the tree lets go of it.
void EIObjectMan::RemoveObjectsFromHouse(ERLevel *level)
{
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext) {
        ISimInstance *instance = (ISimInstance *)node->mValue;
        level->RemoveInstance(instance);
        instance->RemoveSubModelsFromHouse(level);
    }
    // Wii: TRedBlackTree::SafeDeleteAll.
    ERedBlackTree &tree = mTree;
    ERedBlackTreeNode *node = tree.mList.mHead;
    while (node) {
        ISimInstance *instance = (ISimInstance *)node->mValue;
        node = node->mNext;
        instance->SafeDelete();
    }
    tree.RemoveAll();
}

// Wii: GetHandle, a function: the object ID an instance is filed under, or all ones.
inline u32 EIObjectMan::GetHandle(const ISimInstance *instance)
{
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext) {
        if (instance == (ISimInstance *)node->mValue)
            return node->mKey;
    }
    return 0xffffffff;
}

void EIObjectMan::FreeSimsObjectInstance(ISimInstance *instance)
{
    u32 handle = GetHandle(instance);
    mTree.Remove(handle);
    delete instance;
}

int ISimInstance::GetIsPerson()
{
    if (mObject)
        return mObject->GetSelector()->GetIsPerson();
    return 0;
}

// The model of a simulator object on the lot, by what the object is; none for an object without
// graphics.
static inline int GetCount(const ObjAnimDefList *list) { return list ? list->size() : 0; }
ISimInstance *EIObjectMan::AllocSimsObjectInstance(cXObject *object)
{
    s16 *def = object->GetDef();
    if (*(int *)&def[0xe] == 0x7c4)
        return 0;
    CTilePt tile = object->GetCTilePt();
    if (!def)
        return 0;
    ObjAnimDefList *anims = *(ObjAnimDefList **)&def[0x60];
    if (GetCount(anims) <= 0)
        return 0;
    u32 model = (*anims)[0].mModelID;
    if (!model)
        return 0;
    ISimInstance *instance;
    if (def[0xa] == 0) {
        if (anims->mIsWallObject == 1)
            instance = new ISimsWallObjectModel;
        else if (anims->mIsCounterObject == 1)
            instance = new ISimsCounterTopObject;
        else if (EResourceManager::CalcId("boxwood_hedge", true) == model)
            instance = new IShrubObject;
        else
            instance = new ISimsObjectModel;
    } else {
        if (anims->mIsWallObject == 1)
            instance = new ISimsWallObjectModel;
        else if (anims->mIsCounterObject == 1)
            instance = new ISimsCounterTopObject;
        else
            instance = new ISimsMultiTileObjectModel;
    }
    instance->Create(object, mHouse);
    if (!(object->GetDef()[0x5b] & 6))
        instance->CreateShadow();
    return instance;
}

void EIObjectMan::Init()
{
}

// Wii: cXObject::IsWindow, a function there: a portal without the portal tree.
static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)object->GetSelector()->GetFnTable()->HasFunction(kObjEntryPortal) == 0)
        window = true;
    return window;
}

// Makes the instance that draws an object and puts it into the level, with a light on each side
// of a window.
ISimInstance *EIObjectMan::AddObject(cXObject *object, ERLevel *level)
{
    ISimInstance *instance = AllocSimsObjectInstance(object);
    if (instance) {
        if (!mTree.Insert(mHandleGenerator.GetNewHandle(), (u32)instance, false)) {
            delete instance;
            return 0;
        }
        if (level) {
            if (!instance->IsSkydome())
                level->InsertInstance(instance, 0);
            else
                level->InsertSkydomeInstance(instance);
            instance->InsertSubModelsInHouse(level);
            if (!instance->mObject->IsVehicle()) {
                instance->RegisterThisSideFn((u32)object, ThisSide);
                instance->RegisterOtherSideFn((u32)instance, OtherSide);
            }
            instance->RegisterHiddenFn((u32)object, Hidden);
            if (IsWindow(instance->mObject)) {
                if (!instance->mPortalType)
                    instance->mPortalType = 1;
                instance->mLights[0] = new EIPortalPointLight;
                ((EIPortalPointLight *)instance->mLights[0])->SetPortal(instance, false);
                level->InsertLight(instance->mLights[0]);
                instance->mLights[1] = new EIPortalPointLight;
                ((EIPortalPointLight *)instance->mLights[1])->SetPortal(instance, true);
                level->InsertLight(instance->mLights[1]);
            }
        }
    }
    return instance;
}

// eastl::find on tiles, with FTilePt's == inlined, as the game has it here only.
// The coordinates are FInts on Wii, whose own == is what the code shows.
static inline bool SameCoord(int a, int b) { return a == b; }
static inline bool SameTile(const FTilePt &a, const FTilePt &b)
{
    return SameCoord(a.mX, b.mX) && SameCoord(a.mY, b.mY);
}
static inline FTilePt *FindTile(FTilePt *first, FTilePt *last, const FTilePt &tile)
{
    while (first != last && !SameTile(*first, tile))
        ++first;
    return first;
}

// The highlighted instances, without the structures that an object with data 0xD stands on.
void EIObjectMan::GetObjectsWithCursorHighlight(u32 flags, TNodeList<ISimInstance *> &objects)
{
    TileList tiles;
    for (cXObject *object = GetObjectModule()->GetFirst(); object; object = object->GetNext()) {
        if (object->GetData(0xd) && !object->IsStructure()) {
            FTilePt tile = object->GetLocationRef();
            tiles.push_back(tile);
        }
    }
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext) {
        ISimInstance *instance = (ISimInstance *)node->mValue;
        cXObject *object = instance->mObject;
        if (instance->mFlags & flags) {
            bool covered = false;
            if (object->IsStructure()) {
                cXMTObject *lead = object->GetMTObject();
                if (lead) {
                    cXMTObject *part = lead->GetFirstMultiTileObject();
                    while (part) {
                        FTilePt tile = part->GetLocationRef();
                        if (FindTile(tiles.begin(), tiles.end(), tile) != tiles.end())
                            covered = true;
                        part = part->GetNextMultiTileObject();
                    }
                }
            }
            if (!covered)
                objects.AddTail(instance);
        }
    }
}

// Not matching: 54 of 377 words, all registers: the game's reloads start at v0, ours at v1. The
// weight of the variables in APlacementObject's loop decides it (a pointer stepping through the
// table turns every one of them right, but then the loop itself differs, 359 of 373 aligned).
// Tried: the loop as while and do, with break, through a row reference and pointer, the compare
// turned round; the tests as one condition, nested, and through small inline functions; the
// sums written out; the count in a local.
#ifdef NON_MATCHING
typedef eastl::map<ERModel *, model_dat, eastl::less<ERModel *>, eastl::allocator> ModelMap;

// Wii: a function; inlined on PS2. Whether the object marks where a hut goes.
static inline bool APlacementObject(u32 guid)
{
    for (int i = 0; i < 39; i++) {
        if (KFTTarget::HutDataTable[i].mGUID == guid)
            return true;
    }
    return false;
}

// What the lot's objects cost: how many different models, how many objects, a kilobyte figure for
// their animations, how many walls and portals, and the models' bytes. The first 15 objects of
// a certain kind are left out.
void EIObjectMan::CountObjects(f32 &models, f32 &objects, f32 &animations, f32 &portals, f32 &bytes)
{
    models = 0.0f;
    objects = 0.0f;
    animations = 0.0f;
    bytes = 0.0f;
    portals = 0.0f;
    int skipped = 0;
    ModelMap sizes(eastl::allocator("model_dat"));
    for (ERedBlackTreeNode *node = mTree.mList.mHead; node; node = node->mNext) {
        ISimInstance *instance = (ISimInstance *)node->mValue;
        if (instance->GetIsPerson())
            continue;
        if (instance->mObject->mVars[8] & 1)
            continue;
        if (skipped < 15 && instance->mObject && instance->mObject->GetDef()
            && (instance->mObject->GetDef()[0x5b] & 0x10)) {
            skipped++;
            continue;
        }
        ObjSelector *selector = instance->GetSelector();
        if (!selector || selector->GetGUID() == 0x437 || APlacementObject(selector->GetGUID()))
            continue;
        f32 cost = 1.0f;
        EAnimController *controller = &instance->mAnimController;
        if (controller)
            cost += controller->GetNodeCount() * (1.0f / 6.75f);
        ERModel *model = instance->mData.mModel;
        if (model) {
            sizes[model].mSize = model->field_0x10_a;
            sizes[model].mCount++;
            sizes[model].mCost = cost;
        }
        if (instance->mObject->IsStructure() || instance->mObject->IsPortal())
            portals += 1.0f;
        objects += 1.0f;
        animations += cost;
    }
    models = sizes.size();
    ModelMap::iterator it;
    it = sizes.begin();
    for (; it != sizes.end(); ++it) {
        model_dat data = it->second;
        bytes += data.mSize;
    }
}
#endif
