#include "game/simulator/objectdata/XObjLang.h"

// Wii: core2 unity, __ct__19ObjectTypeAttrBlockFii.
ObjectTypeAttrBlock::ObjectTypeAttrBlock(int guid, int numAttr)
{
    mGUID = guid;
    mNumAttr = numAttr;
    if (numAttr >= 0 && numAttr < 0x7D00) {
        mAttrs = new s16[numAttr];
    } else {
        mNumAttr = 0;
        mAttrs = 0;
    }
    Clear();
}

ObjectTypeAttrBlock::~ObjectTypeAttrBlock()
{
    if (mAttrs)
        delete[] mAttrs;
}

void ObjectTypeAttrBlock::Clear()
{
    for (int i = 0; i < mNumAttr; i++)
        mAttrs[i] = 0;
}
