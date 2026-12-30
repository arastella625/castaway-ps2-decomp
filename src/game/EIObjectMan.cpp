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
