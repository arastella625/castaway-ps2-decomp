#include "game/simulator/objectdata/XObjLang.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/CTGMicroTimer.h"
#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/ITreeTableEntry.h"
#include "game/simulator/core2/ObjFnTable.h"
#include "game/simulator/core2/QuickResFile.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/utility/BString2.h"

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

// Wii: StubObject::MakeNewGUID, an unused GUID for a character made in the game.
class StubObject {
public:
    static int MakeNewGUID(); // 0x1E27A0
};

template <class T>
inline T *FileAllocator<T>::Get(const ResFileData *data)
{
    T *file = (T *)Find(data);
    if (!file) {
        file = new T;
        file->field_0x8 = (ResFileData *)data;
        ((iResFile *)file)->Open(*(const StringBuffer *)0, (iResFile::OpenFlags)0);
        if (!file->ValidFile()) {
            delete file;
            return 0;
        }
    }
    AddRef(file);
    return file;
}

template <class T>
inline bool FileAllocator<T>::Release(T *file)
{
    if (ReleaseRef(file)) {
        if (file->ValidFile())
            file->Close();
        delete file;
        return true;
    }
    return false;
}

// A row of the ResFile table; ResFileData names its first 0x38 bytes.
struct ResFileRow {
    u8 mBytes[0x48];
};

// 0x21D8E8. The ID is a row of the ResFile table; -1 is no file.
iResFile *ObjectFolder::GetFileByID(u32 id)
{
    if (id == 0xffffffff)
        return 0;
    if (id == sGlobNamespaceID)
        return mGlobalFile;
    const ERQTable *table = mDatabase->GetTable("ResFile");
    const ResFileData *row = (const ResFileData *)&((ResFileRow *)table->rows)[id];
    return mFiles->Get(row);
}

// 0x21E218. Asks for a type's data, and for a multi-tile type that of each part. 1 once all of
// it is there.
int ObjectFolder::ForceDataPreload(ObjSelector *selector, bool a)
{
    int ready = 1;
    if (selector) {
        if (((int *)selector->GetDefinition())[0x30] == 0) {
            s16 group = selector->GetDefinition()[0xa];
            ObjSelector *part = GetNextSelector(0);
            while (part) {
                if (part->GetDefinition()[0xa] == group && ((int *)part->GetDefinition())[0x30] != 0 &&
                    part->TestFromSameFile(selector)) {
                    forceDataPreload(part, a);
                    if (part->mDataLoaded != 1)
                        ready = 0;
                }
                part = GetNextSelector(part);
            }
        } else {
            forceDataPreload(selector, a);
            if (selector->mDataLoaded != 1)
                ready = 0;
        }
    }
    return ready;
}

// 0x21F340
void ObjectFolder::UnloadData(ObjSelector *selector)
{
    if (selector->mTreeTab) {
        selector->mTreeTab->Release();
        selector->mTreeTab.mObject = 0;
    }
    if (selector->mCachedCatalogResource) {
        delete selector->mCachedCatalogResource;
        selector->mCachedCatalogResource = 0;
    }
    if (selector->mFnTable) {
        selector->mFnTable->Release();
        selector->mFnTable.mObject = 0;
    }
    QuickResFile *file = *(QuickResFile **)selector;
    if (file && mFiles)
        mFiles->Release(file);
    selector->field_0x0 = 0;
    if (selector->mDataRequested == 1)
        Globs::pEORGlobals->UnloadSelectorData(selector);
}

// Wii: FreeUnusedData. Every selector with no objects made from it, other than a character's,
// lets its data go. The timer is never read.
void ObjectFolder::FreeUnusedData()
{
    CTGMicroTimer timer;
    timer.Start();
    SelectorHashIterator it;
    it = mSelectors.begin();
    for (; it != mSelectors.end(); ++it) {
        ObjSelector *selector = *it;
        if (selector->mInstanceCount == 0 && !selector->FromUserObject())
            UnloadData(selector);
    }
    timer.Stop();
}

// Wii: DeleteUserSelectors. Collects the characters' selectors, then unlinks and destroys
// each one.
void ObjectFolder::DeleteUserSelectors()
{
    SelectorHashIterator it;
    // Built from a temporary allocator, as on the Wii (which names it); it takes a stack slot.
    eastl::vector<ObjSelector *, eastl::allocator> users(static_cast<const eastl::allocator &>(eastl::allocator()));
    it = mSelectors.begin();
    for (; it != mSelectors.end(); ++it) {
        ObjSelector *selector = *it;
        if (selector->FromUserObject())
            users.push_back(selector);
    }
    int count = users.size();
    for (int i = 0; i < count; i++) {
        mSelectors.removeNode(users[i]);
        DestroySelector(users[i]);
    }
}

// Wii: DeleteSelectorAnimLists. Frees every selector's animation lists.
void ObjectFolder::DeleteSelectorAnimLists()
{
    SelectorHashIterator it;
    it = mSelectors.begin();
    for (; it != mSelectors.end(); ++it) {
        ObjSelector *selector = *it;
        for (int i = 0; i < 8; i++) {
            if (selector->mAnimTables[i]) {
                AnimTable::DestroyInstance(selector->mAnimTables[i]);
                selector->mAnimTables[i] = 0;
            }
        }
    }
}

// A definition's words 0xA and 0xB: the multi-tile object it belongs to, and its part number,
// -1 for the master.
static inline bool IsMasterObject(const s16 *definition)
{
    return definition[0xa] != 0 && definition[0xb] == -1;
}

// 0x254638
ObjSelector *ObjectFolder::GetNthSubSelector(ObjSelector *selector, int n)
{
    ObjSelector *part = 0;
    s16 group = selector->GetDefinition()[0xa];
    if (group == 0)
        return 0;
    while ((part = GetNextSelector(part)) != 0) {
        if (part->TestFromSameFile(selector) && part->GetDefinition()[0xa] == group &&
            !IsMasterObject(part->GetDefinition())) {
            if (n == 0)
                return part;
            n--;
        }
    }
    return 0;
}

// 0x254718. The selector itself for a single tile, or when no master is found.
ObjSelector *ObjectFolder::GetMasterSelector(ObjSelector *selector)
{
    ObjSelector *part = 0;
    s16 group = selector->GetDefinition()[0xa];
    if (group == 0)
        return selector;
    while ((part = GetNextSelector(part)) != 0) {
        if (part->TestFromSameFile(selector) && part->GetDefinition()[0xa] == group &&
            IsMasterObject(part->GetDefinition()))
            return part;
    }
    return selector;
}

static inline u32 GetRowIndex(ERQuickdata *database, const void *row)
{
    u32 index;
    const ERQTable *table = database->findRow(row, &index);
    u32 result = index;
    if (table)
        return result;
    result = 0xffffffff;
    return result;
}

// 0x2547E0. The namespace of the semi-global trees a file uses, or -1.
u32 ObjectFolder::GetSemiGlobalID(u32 namespaceID)
{
    iResFile *file = GetFileByID(namespaceID);
    if (!file || !file->GetResFileData() || !file->GetResFileData()->mSemiGlobal)
        return 0xffffffff;
    u32 id = GetRowIndex(mDatabase, file->GetResFileData()->mSemiGlobal);
    return id ? id : 0xffffffff;
}

// 0x254948. A character nobody has made yet: a new GUID, a new number and an empty description.
ObjSelector *ObjectFolder::CreateNewUserSelector(bool a)
{
    int guid = StubObject::MakeNewGUID();
    ObjSelector *selector = AddUserSelector(guid, ++mLastUserNumber, a);
    selector->mSimDescription = new CasSimDescription(false);
    return selector;
}

// 0x2549C0
void ObjectFolder::forceDataPreload(ObjSelector *selector, bool a)
{
    if (selector->mDataRequested == 0) {
        Globs::pEORGlobals->LoadSelectorData(selector, a);
        if (selector->field_0x0 == 0)
            *(QuickResFile **)selector = mFiles->Get(selector->mResFileData);
    }
}

// 0x254AB8
void ObjectFolder::DeletingInstance(ObjSelector *selector)
{
    if (--selector->mInstanceCount == 0)
        UnloadData(selector);
}

// 0x254BD8. Resource TATT 1, the type attributes.
int ObjectFolder::Save(iResFile *file)
{
    return ReconSaveObject(this, file, 0x54415454, 1, 0);
}

// 0x254C00
int ObjectFolder::Load(iResFile *file)
{
    return ReconLoadObject(this, file, 0x54415454, 1, 0);
}

int ObjectFolder::CountSelectors()
{
    return mSelectors.size();
}

// 0x21B880. The first selector for null.
ObjSelector *ObjectFolder::GetNextSelector(ObjSelector *selector)
{
    if (selector) {
        SelectorHashIterator it = mSelectors.find(selector->GetGUID());
        ++it;
        selector = *it;
    } else {
        SelectorHashIterator it = mSelectors.begin();
        selector = *it;
    }
    return selector;
}

// 0x21E058. Tells every commander about the GUID that goes, then destroys the selector.
int ObjectFolder::RemoveSelector(ObjSelector *selector)
{
    int guid = selector->GetGUID();
    if (mSelectors.findItem(guid)) {
        GlobalDispatchInline(0x95, guid);
        GlobalDispatchInline(0x89, 0);
        mSelectors.removeNode(selector);
        DestroySelector(selector);
    }
    return 0;
}

// 0x21C338
void ObjectFolder::DestroySelector(ObjSelector *selector)
{
    if (selector->mDataRequested == 1)
        Globs::pEORGlobals->UnloadSelectorData(selector);
    if (selector->mTreeTab) {
        selector->mTreeTab->Release();
        selector->mTreeTab.mObject = 0;
    }
    ObjectDataObjDefinition &definition = selector->mObjDefinition;
    for (int i = 0; i < 8; i++) {
        if (selector->mAnimTables[i]) {
            AnimTable::DestroyInstance(selector->mAnimTables[i]);
            selector->mAnimTables[i] = 0;
        }
    }
    QuickResFile *file = *(QuickResFile **)selector;
    if (file) {
        if (mFiles)
            mFiles->Release(file);
        selector->field_0x0 = 0;
    }
    if (selector->mBehavior) {
        delete selector->mBehavior;
        selector->mBehavior = 0;
    }
    if (selector->mLanguage) {
        delete selector->mLanguage;
        selector->mLanguage = 0;
    }
    if (selector->mSimDescription) {
        delete selector->mSimDescription;
        selector->mSimDescription = 0;
    }
    if (selector->mServiceNPC)
        selector->mServiceNPC = 0;
    if (definition.mDefinition)
        definition.Reset();
    if (selector->mName)
        selector->mName = 0;
    if (selector->mFilename)
        selector->mFilename = 0;
    if (selector->mCachedCatalogResource) {
        delete selector->mCachedCatalogResource;
        selector->mCachedCatalogResource = 0;
    }
    if (selector->mFnTable) {
        selector->mFnTable->Release();
        selector->mFnTable.mObject = 0;
    }
    if (selector->mUserName) {
        delete selector->mUserName;
        selector->mUserName = 0;
    }
    if (selector->mUserLastName) {
        delete selector->mUserLastName;
        selector->mUserLastName = 0;
    }
    selector->DestroyThumbnail();
    delete selector;
}

// 0x21F700. The tree table of the object's own file, else of its semi-global file.
void ObjectFolder::GetTreeTable(ObjSelector *selector)
{
    s16 id = selector->GetEffectiveTreeTableID();
    if (id == 0)
        return;
    ObjectDataID dataID(selector->GetNamespaceID(), id);
    ConsoleAutoRefCount<TreeTab> table;
    GetSmartDataFactory()->GetDataByResFile(0x6bf32230, selector->GetNamespaceID(), table.AsPPTypeParam());
    if (!table)
        return;
    if (table->LoadFromDataID(dataID)) {
        if (!selector->mTreeTab)
            selector->mTreeTab = table;
        return;
    }
    dataID.SetNamespaceID(selector->GetSemiNamespaceID());
    if (table->LoadFromDataID(dataID)) {
        if (!selector->mTreeTab) {
            selector->mTreeTab = table;
            // Reads every advert and does nothing with it.
            int count = table->CountEntries();
            TreeTab *entries = table;
            for (int i = 0; i < count; i++) {
                const ITreeTableEntry *entry = (const ITreeTableEntry *)entries->GetNthEntry(i);
                if (entry) {
                    int ads = entry->CountAds();
                    for (int j = 0; j < ads; j++)
                        entry->GetAd(j);
                }
            }
        }
        return;
    }
}

// 0x21F9B8
void ObjectFolder::ClearAllCaches()
{
    mNamespaces.clear();
    SelectorHashIterator it;
    it = mSelectors.begin();
    for (; it != mSelectors.end(); ++it) {
        ObjSelector *selector = *it;
        selector->ResetAnimTables();
        if (selector->mTreeTab) {
            selector->mTreeTab->Release();
            selector->mTreeTab.mObject = 0;
        }
        if (selector->mFnTable) {
            selector->mFnTable->Release();
            selector->mFnTable.mObject = 0;
        }
    }
}

// Wii: ERQuickdata::FindRow<ResFile>, a file's place in its table.
static inline bool FindRow(ERQuickdata *database, const void *row, u32 *result)
{
    u32 index;
    if (database->findRow(row, &index)) {
        *result = index;
        return true;
    }
    *result = 0xffffffff;
    return false;
}

// 0x21CA30
bool ObjectFolder::AddSelector(ObjDefinition *definition, const char *name, const char *filename,
                               ResFileData *data, s16 id, ServiceNPCData *npc)
{
    bool leftOut = definition->field_0x20 && field_0x670;
    if (leftOut)
        return false;
    ObjSelector *selector = new ObjSelector;
    // Declared before the hash list is counted: the two addresses take their stack slots in this order.
    Behavior **behavior = &selector->mBehavior;
    selector->mObjDefinition.SetOwnDefinition(definition);
    selector->field_0xa0 = mSelectors.size();
    selector->mFolder = this;
    selector->mResFileData = data;
    selector->mServiceNPC = npc;
    if (npc)
        selector->SetUserName(BString2(npc->mName ? *npc->mName : 0));
    u32 index;
    if (FindRow(mDatabase, data, &index))
        selector->mNamespaceID = index;
    else
        selector->mNamespaceID = 0xffffffff;
    if (data->mSemiGlobal) {
        if (FindRow(mDatabase, data->mSemiGlobal, &index))
            selector->mSemiNamespaceID = index;
        else
            selector->mSemiNamespaceID = 0xffffffff;
    }
    selector->mName = name;
    selector->mFilename = filename;
    selector->SetDefID(id);
    selector->SetLocation(0);
    selector->mLanguage = new XObjLang(selector);
    if (GetSmartDataFactory()->GetData(0x9f2bc11c, ObjectDataID(selector->mNamespaceID, 0), behavior))
        selector->mBehavior->Init(selector->mLanguage, selector);
    int numAttr = definition->mNumTypeAttributes;
    if (numAttr) {
        ObjectTypeAttrBlock *block = new ObjectTypeAttrBlock(definition->mGUID, numAttr);
        mTypeAttrBlocks.push_back(block);
    }
    if (selector->mSimDescription == 0)
        selector->mObjDefinition.Detach();
    mSelectors.addNode(selector);
    return true;
}

// 0x21C5A0. The selector of a character. Null for no GUID or one that is taken.
ObjSelector *ObjectFolder::AddUserSelector(int guid, s16 number, bool pet)
{
    if (guid == 0 || GetSelectorByGUIDInline(guid))
        return 0;
    ObjDefinition *definition = new ObjDefinition;
    if (pet)
        *definition = *mPetDefinition;
    else
        *definition = *mUserDefinition;
    definition->mGUID = guid;
    definition->mResourceID = number;
    ObjSelector *selector = new ObjSelector;
    selector->mObjDefinition.SetOwnDefinition(definition);
    selector->field_0xa0 = mSelectors.size();
    selector->mFolder = this;
    iResFile *file = pet ? GetFileByID(mPetNamespaceID) : GetFileByID(mUserNamespaceID);
    selector->mResFileData = file ? file->GetResFileData() : 0;
    if (pet) {
        selector->mNamespaceID = mPetNamespaceID;
        selector->mSemiNamespaceID = GetSemiGlobalID(mPetNamespaceID);
    } else {
        selector->mNamespaceID = mUserNamespaceID;
        selector->mSemiNamespaceID = GetSemiGlobalID(mUserNamespaceID);
    }
    selector->mName = "UserDefined";
    if (pet)
        selector->mFilename = "template_pet";
    else
        selector->mFilename = "template_person";
    selector->SetDefID(0x80);
    selector->SetLocation(1);
    selector->mLanguage = new XObjLang(selector);
    if (GetSmartDataFactory()->GetData(0x9f2bc11c, ObjectDataID(selector->mNamespaceID, 0), &selector->mBehavior))
        selector->mBehavior->Init(selector->mLanguage, selector);
    if (definition->mNumTypeAttributes) {
        ObjectTypeAttrBlock *block = new ObjectTypeAttrBlock(definition->mGUID, definition->mNumTypeAttributes);
        mTypeAttrBlocks.push_back(block);
    }
    mSelectors.addNode(selector);
    return selector;
}
