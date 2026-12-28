#include "common/eastl.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/objectdata/XObjLang.h"

// A number that changes when a tree or any tree it calls does: the tree's own version in the
// high half, and the sum of the versions of all the trees that it reaches in the low half.
int Behavior::GetCumulativeTreeVersion(int tree)
{
    s16 treeID = tree;
    eastl::vector<s16, eastl::allocator> pending = eastl::allocator();
    eastl::vector<s16, eastl::allocator> seen = eastl::allocator();
    pending.clear();
    seen.clear();
    pending.push_back(treeID);
    ConsoleAutoRefCount<ObjectDataBehaviorTree> resource;
    while (pending.size()) {
        s16 id = pending[pending.size() - 1];
        pending.pop_back();
        if (eastl::find(seen.begin(), seen.end(), id) == seen.end()) {
            seen.push_back(id);
            if (GetTree(id, resource.AsPPTypeParam(), true)) {
                int count = resource->GetNumNodes();
                for (int i = 0; i < count; i++) {
                    BehaviorNode *node = resource->GetNode(i);
                    if (node->GetTreeID() >= 0x100)
                        pending.push_back(node->GetTreeID());
                }
            }
        }
    }
    int version = 0;
    if (GetTree(treeID, resource.AsPPTypeParam(), true))
        version = resource->GetTreeVersion() << 16;
    for (s16 *i = seen.begin(); i != seen.end(); ++i) {
        if (GetTree(*i, resource.AsPPTypeParam(), true))
            version += resource->GetTreeVersion();
    }
    return version;
}
