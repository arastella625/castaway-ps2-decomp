#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/ObjFnTable.h"

#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/manager/EShaderManager.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/utility/BString2.h"
#include "game/simulator/utility/StackString.h"

#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core/CatalogResourceImpl.h"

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

// Wii: GetFnTable. The table is made and loaded on first use; an object whose file has no table
// gets one built from the global init and main trees. The callers see ObjSelector.h's stand-in.
ObjectFunctionTable *ObjSelector::GetFnTable()
{
    if (mFnTable == 0) {
        ObjFnTable *table = ObjFnTable::CreateInstance();
        if (table != mFnTable) {
            if (table)
                table->AddRef();
            if (mFnTable)
                mFnTable->Release();
            mFnTable = table;
        }
        if (mFnTable->Load(mNamespaceID, GetDefID()) == -98)
            mFnTable->BuildFromOldEntries((const ObjDefinition *)mDefinition);
    }
    return (ObjectFunctionTable *)mFnTable;
}

// Wii: GetMasterSelector, asked of the folder once and kept.
ObjSelector *ObjSelector::GetMasterSelector()
{
    if (mMasterSelector == 0)
        mMasterSelector = mFolder->GetMasterSelector(this);
    return mMasterSelector;
}

// Wii: the definition's word at 0x1C.
int ObjSelector::GetGUID() const
{
    return ((const int *)mDefinition)[0x1c / 4];
}

ELocString ObjSelector::GetSelectorCatalogName()
{
    return GetMasterSelectorInline()->GetSelectorCatalogResource()->GetName();
}

ELocString ObjSelector::GetSelectorCatalogDescription()
{
    return GetMasterSelectorInline()->GetSelectorCatalogResource()->GetDescription();
}

// Wii: GetIsPerson, the definition's word 9 (the object type) being 2.
bool ObjSelector::GetIsPerson()
{
    return mDefinition[9] == 2;
}

// Wii: GetIsMultiTileSubObject: not single-tile (definition word 10) and not the master
// object (word 11 is -1 for it).
int ObjSelector::GetIsMultiTileSubObject()
{
    return mDefinition[10] != 0 && mDefinition[11] != -1;
}

// Wii: GetInitTreeVersion and GetMainTreeVersion, the cumulative version of the tree at entry
// point 0 (init) or 1 (main), asked once and kept.
int ObjSelector::GetInitTreeVersion()
{
    if (mInitTreeVersion == -1)
        mInitTreeVersion = mBehavior->GetCumulativeTreeVersion(GetFnTable()->HasFunction(0));
    return mInitTreeVersion;
}

int ObjSelector::GetMainTreeVersion()
{
    if (mMainTreeVersion == -1)
        mMainTreeVersion = mBehavior->GetCumulativeTreeVersion(GetFnTable()->HasFunction(1));
    return mMainTreeVersion;
}

// Wii: BString2's operator new, inlined here.
inline void *BString2::operator new(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }

void ObjSelector::SetUserName(const BString2 &name)
{
    if (!mUserName)
        mUserName = new BString2();
    *mUserName = name;
}

void ObjSelector::SetUserLastName(const BString2 &name)
{
    if (!mUserLastName)
        mUserLastName = new BString2();
    *mUserLastName = name;
}

void ObjSelector::DestroyThumbnail()
{
    if (mThumbnail && mThumbnail->GetRefCount()) {
        _shaderman.DelRef(mThumbnail, 0);
        mThumbnail = 0;
    }
}

void ObjSelector::GetShortFilename(StringBuffer *name)
{
    StackString<260> path(mFilename);
    StackString<260> shortName;
    ExtractFileName(path, shortName);
    name->copy(shortName);
}

void ObjSelector::SetSimDescription(CasSimDescription *description)
{
    if (mSimDescription) {
        delete mSimDescription;
        mSimDescription = 0;
    }
    mSimDescription = description;
}
