#include "game/simulator/objectdata/XObjLang.h"

// Wii: GetPlaceholder, the selector with GUID 0x7FD96B54 (cXObject::PostLoad swaps it in for
// an object whose own selector needs a reset). Wii calls GetSelectorByGUID; PS2 inlines the
// hash list's find.
ObjSelector *ObjectFolder::GetPlaceholder()
{
    return GetSelectorByGUIDInline(0x7fd96b54);
}

// Wii: GetTypeAttrBlock, a linear search by GUID.
ObjectTypeAttrBlock *ObjectFolder::GetTypeAttrBlock(int guid)
{
    for (ObjectTypeAttrBlock **it = mTypeAttrBlocks.begin(); it != mTypeAttrBlocks.end(); ++it) {
        if ((*it)->mGUID == guid)
            return *it;
    }
    return 0;
}

// 0x254590. Wii: GetSelectorByGUID, the hash lookup that moves a found selector to the front
// of its bucket. Through GetSelectorByGUIDInline, one inline deeper, the bucket address and the
// key's stack store swap (2 words).
ObjSelector *ObjectFolder::GetSelectorByGUID(int guid)
{
    return mSelectors.findItem(guid);
}

// Wii: CreatingResFile and DeletingResFile, empty on PS2 (SeqResFile's constructor and
// destructor call them).
void ObjectFolder::CreatingResFile(iResFile *file)
{
}

void ObjectFolder::DeletingResFile(iResFile *file)
{
}
