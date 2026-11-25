#include "game/simulator/core/ObjSelector.h"

#include "game/simulator/objectdata/XObjLang.h"

// The block is found by definition +0xB8, or by the GUID (+0x1C) when that's 0. A definition
// with no block has no type attributes: the count is 0 and the array null.
inline int TypeAttrID(const s16 *definition)
{
    const int *words = (const int *)definition;
    int id = words[0xb8 / 4];
    if (id == 0)
        id = words[0x1c / 4];
    return id;
}

int ObjSelector::CountTypeAttributes()
{
    ObjectTypeAttrBlock *block = mFolder->GetTypeAttrBlock(TypeAttrID(mDefinition));
    if (block == 0)
        return 0;
    return block->mNumAttr;
}

s16 *ObjSelector::GetTypeAttributes()
{
    ObjectTypeAttrBlock *block = mFolder->GetTypeAttrBlock(TypeAttrID(mDefinition));
    if (block == 0)
        return 0;
    return block->mAttrs;
}

// Wii: ObjSelector::GetTreeTable. The table is loaded the first time it's asked for.
TreeTab *ObjSelector::GetTreeTab()
{
    if (!mTreeTab)
        mFolder->GetTreeTable(this);
    return mTreeTab;
}

// Wii: GetMasterSelector, asked of the folder once and kept.
ObjSelector *ObjSelector::GetMasterSelector()
{
    if (mMasterSelector == 0)
        mMasterSelector = mFolder->GetMasterSelector(this);
    return mMasterSelector;
}

// Wii: GetIsPerson, the definition's word 9 (the object type) being 2.
int ObjSelector::GetIsPerson()
{
    return mDefinition[9] == 2;
}
