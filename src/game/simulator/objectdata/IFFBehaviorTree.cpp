#include "game/simulator/objectdata/IFFBehaviorTree.h"
#include "game/simulator/core/Behavior.h"

int IFFBehaviorTree::GetDataSourceType() const
{
    return 2;
}

void IFFBehaviorTree::AddRef()
{
    field_0x60++;
}

// The class's base is Wii's ObjectDataBehaviorTree, which this generated header doesn't
// declare yet. Through it, the calls take the base's vtable slots, as the game does.
static inline ObjectDataBehaviorTree *AsTree(IFFBehaviorTree *tree)
{
    return (ObjectDataBehaviorTree *)tree;
}

// Wii: IConsoleUnknown::Release. At 0 the tree deletes itself through its virtual destructor.
int IFFBehaviorTree::Release()
{
    int count = field_0x60 - 1;
    field_0x60 = count;
    if (count != 0)
        return count;
    delete AsTree(this);
    return 0;
}

int IFFBehaviorTree::LoadOnlyNameAndIDFromIndex(u32 index, int a)
{
    return AsTree(this)->LoadFromIndex(index, a);
}
int IFFBehaviorTree::GetFromDataID(const ObjectDataID &id)
{
    return AsTree(this)->LoadFromDataID(id);
}

// The behaviour tree's interface ID, 0x2BEB2426, or 1; AddRef through the base's vtable.
int IFFBehaviorTree::QueryInterface(u32 id, void **out)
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
