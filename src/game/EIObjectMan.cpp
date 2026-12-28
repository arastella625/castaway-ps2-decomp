#include "base/core/ENodeList.h"
#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"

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
            instance->BaseSimInstance()->ApplyFlags();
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

// 0x3377E0: 189 of the game's 240 words line up with our 217. The models' constructors each store a
// third table at +0x380, the IBaseSimInstance part's, which ISimInstance.h has as raw words, so
// `new` can't give it until that base is laid out. The tests before the first `new` differ by a
// few words as well. Tried: a return for each test, and one return for the three.
#ifdef NON_MATCHING
#include "common/Vector.h"
#include "game/level/EResourceManager.h"
#include "game/ISimsObjectModel.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/cXObject.h"

// An object definition's list of graphics, with what follows it: two bytes that choose the
// model's class. Names ours, from the classes they choose.
struct ObjAnimDefList : public VECTOR<ObjAnimDef> {
    u8 field_0x4;        // 0x4
    u8 mIsWallObject;    // 0x5
    u8 mIsCounterObject; // 0x6
};

// The model of a simulator object on the lot, by what the object is; none for an object without
// graphics.
ISimInstance *EIObjectMan::AllocSimsObjectInstance(cXObject *object)
{
    s16 *def = object->GetDef();
    if (*(int *)&def[0xe] == 0x7c4)
        return 0;
    CTilePt tile = object->GetCTilePt();
    ObjAnimDefList *anims;
    u32 model;
    if (!def || (anims = *(ObjAnimDefList **)&def[0x60], (anims ? anims->size() : 0) <= 0)
        || !(model = (*anims)[0].mModelID))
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
#endif
