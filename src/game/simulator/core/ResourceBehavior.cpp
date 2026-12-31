#include "game/simulator/core/ResourceBehavior.h"

#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/EdithTreeSet.h"
#include "game/simulator/objectdata/ResourceBehaviorTree.h"
#include "game/simulator/objectdata/XObjLang.h"

// 0x246508. Wii: the constructor.
ResourceBehavior::ResourceBehavior()
    : mRefCount(0)
{
    mPrivateTrees = 0;
    mSemiGlobalTrees = 0;
    mGlobalTrees = 0;
}

// 0x246530. Wii: the destructor.
ResourceBehavior::~ResourceBehavior()
{
    do {
        if (mPrivateTrees) {
            mPrivateTrees->DelRef();
            mPrivateTrees = 0;
        }
    } while (0);
    do {
        if (mSemiGlobalTrees) {
            mSemiGlobalTrees->DelRef();
            mSemiGlobalTrees = 0;
        }
    } while (0);
    do {
        if (mGlobalTrees) {
            mGlobalTrees->DelRef();
            mGlobalTrees = 0;
        }
    } while (0);
}

// 0x1E8D28. Wii: Init. Takes the three tree sets an object can call: its own file's, its
// semi-global file's and the global file's.
void ResourceBehavior::Init(Language *language, ObjSelector *selector)
{
    InitInline(language, selector);
    if (selector->mResFileData->mTreeSetID)
        mPrivateTrees = (EREdithTreeSet *)_edithtreesetman.AddRef(selector->mResFileData->mTreeSetID, 0, 0);
    else
        mPrivateTrees = 0;
    if (selector->mResFileData->mSemiGlobal)
        mSemiGlobalTrees = (EREdithTreeSet *)_edithtreesetman.AddRef(
            selector->mResFileData->mSemiGlobal->mTreeSetID, 0, 0);
    const ResFileData *global = GetObjectFolder()->GetFileByID(sGlobNamespaceID)->GetResFileData();
    mGlobalTrees = (EREdithTreeSet *)_edithtreesetman.AddRef(global->mTreeSetID, 0, 0);
}

// 0x2465C0. Wii: CountTrees.
int ResourceBehavior::CountTrees(s16 treeClass)
{
    EREdithTreeSet *trees = GetTreeSet(treeClass);
    if (!trees)
        return 0;
    return trees->mCount;
}

// 0x246630. Wii: GetTreeIDByName. The object's own trees first, then its group's, then the
// global ones. An object without trees of its own gives the search a null set.
s16 ResourceBehavior::GetTreeIDByName(const char *name)
{
    int id = mPrivateTrees->GetTreeIDByName(name);
    if (id == 0 && mSemiGlobalTrees)
        id = mSemiGlobalTrees->GetTreeIDByName(name);
    if (id == 0)
        id = mGlobalTrees->GetTreeIDByName(name);
    return id;
}

// 0x1E8EC0. Wii: GetTreeByIndex. The index counts from 1 within one class of trees.
int ResourceBehavior::GetTreeByIndex(int index, s16 treeClass, ObjectDataBehaviorTree **result)
{
    EREdithTreeSet *trees = GetTreeSet(treeClass);
    if (trees == 0)
        return 0;
    int found = trees->GetTreeIDByIndex(index);
    if (found == 0)
        return 0;
    return GetTreeInline(found, result, true);
}

// 0x2466A0. Wii: QueryInterface.
int ResourceBehavior::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x9f2bc11c:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

// 0x246710. Wii: AddRef.
int ResourceBehavior::AddRef()
{
    return ++mRefCount;
}

// 0x246720. Wii: Release.
int ResourceBehavior::Release()
{
    if (--mRefCount != 0)
        return mRefCount;
    delete this;
    return 0;
}
