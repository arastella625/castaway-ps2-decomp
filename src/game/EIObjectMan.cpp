#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"

// Wii: ENodeList, a list of pointers. EGlobal.cpp has the nodes.
class ENodeList {
public:
    void AddTail(void *data); // 0x3DCF30
};

EIObjectMan::EIObjectMan(EHouse *house) : field_0x0(0)
{
    mHouse = house;
}

EIObjectMan::~EIObjectMan()
{
    mTree.RemoveAll();
    field_0x0 = 0;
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
    for (ERedBlackTree::Node *node = mTree.mHead; node; node = node->mNext)
        ((ISimInstance *)node->mData)->mFlags &= ~bits;
}

void EIObjectMan::GetObjects(ENodeList &list)
{
    for (ERedBlackTree::Node *node = mTree.mHead; node; node = node->mNext)
        list.AddTail(node->mData);
}

void EIObjectMan::PostLoad()
{
    ReOrientHouse(false);
}

void EIObjectMan::ReOrientHouse(bool)
{
    for (ERedBlackTree::Node *node = mTree.mHead; node; node = node->mNext) {
        ISimInstance *instance = (ISimInstance *)node->mData;
        if (!instance->GetIsPerson())
            instance->BaseSimInstance()->ApplyFlags();
    }
}

// Each instance leaves the level, then the tree lets go of it.
void EIObjectMan::RemoveObjectsFromHouse(ERLevel *level)
{
    for (ERedBlackTree::Node *node = mTree.mHead; node; node = node->mNext) {
        ISimInstance *instance = (ISimInstance *)node->mData;
        level->RemoveInstance(instance);
        instance->RemoveSubModelsFromHouse(level);
    }
    // Wii: TRedBlackTree::SafeDeleteAll.
    ERedBlackTree &tree = mTree;
    ERedBlackTree::Node *node = tree.mHead;
    while (node) {
        ISimInstance *instance = (ISimInstance *)node->mData;
        node = node->mNext;
        instance->SafeDelete();
    }
    tree.RemoveAll();
}

// Wii: GetHandle, a function: the object ID an instance is filed under, or all ones.
inline u32 EIObjectMan::GetHandle(const ISimInstance *instance)
{
    for (ERedBlackTree::Node *node = mTree.mHead; node; node = node->mNext) {
        if (instance == node->mData)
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
