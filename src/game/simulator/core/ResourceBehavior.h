#ifndef GAME_SIMULATOR_CORE_RESOURCEBEHAVIOR_H
#define GAME_SIMULATOR_CORE_RESOURCEBEHAVIOR_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/objectdata/ResourceBehaviorTree.h"

class EREdithTreeSet;

// Wii: ResourceBehavior, the Behavior of an object whose trees come as resources, one set per
// file (vtable 0x4BC3D8).
class ResourceBehavior : public Behavior {
public:
    EREdithTreeSet *mPrivateTrees;    // 0x10  the object's own file. Names ours.
    EREdithTreeSet *mSemiGlobalTrees; // 0x14  its group's file, or 0
    EREdithTreeSet *mGlobalTrees;     // 0x18  the global file
    s32 mRefCount;                    // 0x1c

    ResourceBehavior();
    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
    virtual ~ResourceBehavior();
    virtual void Init(Language *language, ObjSelector *selector);
    virtual int CountTrees(s16 treeClass);
    virtual int GetTreeByIndex(int index, s16 treeClass, ObjectDataBehaviorTree **result);
    virtual s16 GetTreeIDByName(const char *name);

    // The set of one of GetTreeClass's classes; inline in CountTrees and GetTreeByIndex.
    EREdithTreeSet *GetTreeSet(s16 treeClass)
    {
        EREdithTreeSet *trees = 0;
        switch (treeClass) {
        case 1:
            trees = mGlobalTrees;
            break;
        case 2:
            trees = mPrivateTrees;
            break;
        case 3:
            trees = mSemiGlobalTrees;
            break;
        }
        return trees;
    }
};

// Keeps three cached trees, made by the first behaviour.
inline void Behavior::InitInline(Language *language, ObjSelector *selector)
{
    mLanguage = language;
    mSelector = selector;
    field_0xc = language->GetSwizzler();
    if (s_cachedTrees.size() == 0) {
        for (int i = 0; i < 3; i++) {
            ResourceBehaviorTree *made = new ResourceBehaviorTree;
            ObjectDataBehaviorTree *tree = made;
            made->AddRef();
            s_cachedTrees.push_back(tree);
        }
    }
    s_count++;
}

// The body of GetTree, which GetTreeByIndex has inline.
inline int Behavior::GetTreeInline(s16 treeID, ObjectDataBehaviorTree **result, bool load)
{
    u32 resFile = GetResFileID(treeID);
    if (resFile == (u32)-1)
        return 0;
    ObjectDataID id(resFile, (u16)treeID);
    if (*result == 0)
        GetSmartDataFactory()->GetData(0x2beb2426, id, result);
    if (*result != 0) {
        if (load)
            return (*result)->LoadFromDataID(id);
        return (*result)->GetFromDataID(id);
    }
    return 0;
}

#endif
