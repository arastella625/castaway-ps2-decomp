#include "game/simulator/objectdata/ResourceBehaviorTree.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core2/TreeStack.h"
#include "game/level/EResource.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/objectdata/EdithTreeSet.h"
#include "game/simulator/objectdata/XObjLang.h"

ResourceBehaviorTree::ResourceBehaviorTree()
{
    field_0x64 = 0;
    mResource = 0;
}

int ResourceBehaviorTree::GetDataSourceType() const
{
    return 8;
}

int ResourceBehaviorTree::SaveDataByID(const ObjectDataID &a)
{
    return 0;
}

int ResourceBehaviorTree::AddRef()
{
    return ++field_0x64;
}

// Calls through the base, as the game makes them.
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

void *ResourceBehaviorTree::operator new(unsigned int size)
{
    if (size == sizeof(ResourceBehaviorTree)) {
        void *block = g_poolResourceBehaviorTree.Alloc();
        if (block)
            return block;
    }
    return MainHeap()->MallocWrapper(size, 0);
}

void ResourceBehaviorTree::operator delete(void *block)
{
    if (g_poolResourceBehaviorTree.Contains(block))
        g_poolResourceBehaviorTree.Free(block);
    else
        MainHeap()->Free(block);
}

// Wii: Unload, inlined. The resource pointer is cleared twice, as on Wii; the do-while of
// RESOURCE_DELREF aligns the label after it (GetFromDataID's nop).
static inline void UnloadTree(ResourceBehaviorTree *tree)
{
    if (tree->mLoaded) {
        RESOURCE_DELREF(tree->mResource);
        tree->mResource = 0;
        tree->mLoaded = 0;
    }
}

ResourceBehaviorTree::~ResourceBehaviorTree()
{
    UnloadTree(this);
}

// Wii: the tree's body from its namespace's tree set. A namespace without one yet gets it from
// the tree-set manager, by the id its resource file names.
int ResourceBehaviorTree::GetFromDataID(const ObjectDataID &id)
{
    UnloadTree(this);
    NamespaceSelector *selector = GetObjectFolder()->GetNamespaceSelector(id.GetNamespaceID());
    mResource = selector->GetTreeSetResource();
    mID = id;
    if (mResource == 0) {
        iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
        mResource = (EREdithTreeSet *)_edithtreesetman.GetRef(file->GetResFileData()->mTreeSetID);
        selector->SetTreeSetResource(mResource);
    }
    if (mResource) {
        mHeader = mResource->GetBehaviorTree(id.GetResourceID());
        mLoaded = 0;
    } else {
        mHeader = 0;
    }
    return mHeader != 0;
}

// Wii: the tree with this ID in a namespace. The namespace's tree set is kept when the ID is in
// the same one; otherwise the tree is unloaded and the set counted again from the manager.
int ResourceBehaviorTree::LoadFromDataID(const ObjectDataID &id)
{
    if (id.GetNamespaceID() == mID.GetNamespaceID() && mResource) {
        u16 resourceID = id.GetResourceID();
        mID = id;
        mHeader = mResource->GetBehaviorTree(resourceID);
        if (mHeader)
            return 1;
    }
    UnloadTree(this);
    mID = id;
    iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    mResource = (EREdithTreeSet *)_edithtreesetman.AddRef(file->GetResFileData()->mTreeSetID, 0, 0);
    if (mResource) {
        mHeader = mResource->GetBehaviorTree(id.GetResourceID());
        mLoaded = 1;
    } else {
        mHeader = 0;
    }
    return mHeader != 0;
}

// Wii: the same by position in the namespace's tree set.
// BUG: the shortcut for a set already held looks the index up as a tree ID; only the full load
// turns it into one with GetTreeIDByIndex.
int ResourceBehaviorTree::LoadFromIndex(u32 namespaceID, int index)
{
    if (namespaceID == mID.GetNamespaceID() && mResource) {
        mID.SetResourceID(index);
        mHeader = mResource->GetBehaviorTree(index);
        if (mHeader)
            return 1;
    }
    UnloadTree(this);
    iResFile *file = GetObjectFolder()->GetFileByID(namespaceID);
    mResource = (EREdithTreeSet *)_edithtreesetman.AddRef(file->GetResFileData()->mTreeSetID, 0, 0);
    if (mResource) {
        int treeID = mResource->GetTreeIDByIndex(index);
        mHeader = mResource->GetBehaviorTree(treeID);
        mID.SetNamespaceID(namespaceID);
        mID.SetResourceID(treeID);
        mLoaded = 1;
    } else {
        mHeader = 0;
    }
    return mHeader != 0;
}
