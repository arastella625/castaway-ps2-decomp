#ifndef GAME_SIMULATOR_OBJECTDATA_RESOURCEBEHAVIORTREE_H
#define GAME_SIMULATOR_OBJECTDATA_RESOURCEBEHAVIORTREE_H

#pragma interface

#include "common/types.h"
#include "base/core/FastAllocPool.h"
#include "game/simulator/core/Behavior.h"

class EREdithTreeSet;

// Wii: ResourceBehaviorTree, a tree loaded from a game resource (vtable 0x4BD780). The
// virtual functions are in its vtable's order; the ones not written yet are only declared.
class ResourceBehaviorTree : public ObjectDataBehaviorTree {
public:
    EREdithTreeSet *mResource; // 0x60  Wii +0x5C; dropped with DelRef when the tree is unloaded
    s32 field_0x64;            // 0x64  the reference count

    ResourceBehaviorTree(); // 0x25C018
    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
    virtual int LoadFromDataID(const ObjectDataID &id);
    virtual int LoadFromIndex(u32 index, int a);
    virtual int SaveDataByID(const ObjectDataID &a);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a);
    virtual ~ResourceBehaviorTree();
    virtual int GetFromDataID(const ObjectDataID &id);

    // Trees of this class's size come from g_poolResourceBehaviorTree, the rest from the heap.
    static void *operator new(unsigned int size);
    static void operator delete(void *block);
};

// Wii: g_poolResourceBehaviorTree, the pool the trees are allocated from.
extern FastAllocPool g_poolResourceBehaviorTree;

#endif
