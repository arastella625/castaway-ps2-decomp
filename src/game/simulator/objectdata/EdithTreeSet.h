#ifndef GAME_SIMULATOR_OBJECTDATA_EDITHTREESET_H
#define GAME_SIMULATOR_OBJECTDATA_EDITHTREESET_H

#include "common/types.h"
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"

struct BehaviorHeader;

// Wii: EREdithTreeSet, a namespace's behaviour trees as one resource. Declared here for
// ResourceBehaviorTree, which takes a tree's body out of it; its own code is engine/resource.
class EREdithTreeSet : public EResource {
public:
    // A binary search of 12-byte entries by tree ID; the body at +8, or 0 (Wii body).
    BehaviorHeader *GetBehaviorTree(int id); // 0x451028
    // The ID of the tree at a 1-based index (Wii name; ResourceBehaviorTree::LoadFromIndex).
    int GetTreeIDByIndex(int index);         // 0x451090
};

// Wii: EEdithTreeSetMan, the manager of those resources. Declared with the one pure slot so
// that the object below can be.
class EEdithTreeSetMan : public EResourceManager {
public:
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
};

extern EEdithTreeSetMan _edithtreesetman; // 0x589788

#endif
