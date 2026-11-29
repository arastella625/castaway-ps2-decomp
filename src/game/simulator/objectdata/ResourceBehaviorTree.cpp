#include "game/simulator/objectdata/ResourceBehaviorTree.h"
#include "game/simulator/core/Behavior.h"

int ResourceBehaviorTree::GetDataSourceType() const
{
    return 8;
}

int ResourceBehaviorTree::SaveDataByID(const ObjectDataID &a)
{
    return 0;
}

void ResourceBehaviorTree::AddRef()
{
    field_0x64++;
}

// The class's base is Wii's ObjectDataBehaviorTree, which this generated header doesn't
// declare yet. Through it, the calls take the base's vtable slots, as the game does.
static inline ObjectDataBehaviorTree *AsTree(ResourceBehaviorTree *tree)
{
    return (ObjectDataBehaviorTree *)tree;
}

// Wii: IConsoleUnknown::Release. At 0 the tree deletes itself through its virtual destructor.
int ResourceBehaviorTree::Release()
{
    int count = field_0x64 - 1;
    field_0x64 = count;
    if (count != 0)
        return count;
    delete AsTree(this);
    return 0;
}

int ResourceBehaviorTree::LoadOnlyNameAndIDFromIndex(u32 index, int a)
{
    return AsTree(this)->LoadFromIndex(index, a);
}

// The behaviour tree's interface ID, 0x2BEB2426, or 1; AddRef through the base's vtable.
int ResourceBehaviorTree::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x2beb2426:
        AsTree(this)->AddRef();
        *out = this;
        return 1;
    case 1:
        AsTree(this)->AddRef();
        *out = this;
        return 1;
    }
    return 0;
}
