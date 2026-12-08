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
