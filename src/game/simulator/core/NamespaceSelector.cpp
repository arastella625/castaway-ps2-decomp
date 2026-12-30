#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/objectdata/EdithTreeSet.h"

// Wii: the selector's tree-set resource, which ResourceBehaviorTree::GetFromDataID fetches and
// fills in. Setting it drops the old resource unless it is the same one, then counts the new.

EREdithTreeSet *NamespaceSelector::GetTreeSetResource()
{
    return mTreeSet;
}

void NamespaceSelector::SetTreeSetResource(EREdithTreeSet *treeSet)
{
    if (mTreeSet && mTreeSet != treeSet)
        mTreeSet->DelRef();
    mTreeSet = treeSet;
    if (treeSet)
        treeSet->AddRef();
}

ObjectDataBehaviorConstants *NamespaceSelector::GetBehaviorConstants(s16 id)
{
    return GetBehaviorConstantsInline(id);
}

NamespaceSelector::~NamespaceSelector()
{
    FlushAllCaches();
}

// The map's nodes go with a temporary that takes them.
void NamespaceSelector::FlushAllCaches()
{
    typedef eastl::map<int, int, eastl::less<int>, eastl::allocator> IntMap;
    mConstants.clear();
    mStringSets.clear();
    IntMap old = IntMap(eastl::allocator());
    old.swap(field_0x2c);
    mSounds.clear();
    if (mTreeSet) {
        mTreeSet->DelRef();
        mTreeSet = 0;
    }
}
