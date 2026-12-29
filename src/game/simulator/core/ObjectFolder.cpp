#include "game/simulator/objectdata/XObjLang.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "common/ReconBuffer.h"
#include "engine/core/EApp.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/CTGMicroTimer.h"
#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/core/Commander.h"
#include "game/GameData.h"
#include "game/simulator/core/FileAllocator.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectSaveTypeTable.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/UserDataSaveLoad.h"
#include "game/simulator/core2/ThumbnailLoader.h"
#include "game/simulator/core2/ITreeTableEntry.h"
#include "game/simulator/core2/ObjFnTable.h"
#include "game/simulator/core2/QuickResFile.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/objectdata/EdithTreeSet.h"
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
    return GetTypeAttrBlockInline(guid);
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

// Wii: ResFile, a row of the ResFile table.
struct ResFileRow : public ResFileData {
    const char *mNPCName; // 0x38  the file's row in the Sim::NPC table, or 0. Name ours
    u8 pad_0x3c[0xc];
};
// Wii: GlobalResFile, a file by what it's for.
struct GlobalResFile {
    const ResFileRow *mFile; // 0x0  name ours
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
inline void ObjectFolder::ForceDataPreloadInline(ObjSelector *selector, bool a)
{
    if (selector->mDataRequested == 0) {
        Globs::pEORGlobals->LoadSelectorData(selector, a);
        if (selector->field_0x0 == 0)
            *(QuickResFile **)selector = mFiles->Get(selector->mResFileData);
    }
}

void ObjectFolder::forceDataPreload(ObjSelector *selector, bool a)
{
    ForceDataPreloadInline(selector, a);
}

// Counts one more object of the type, and has its data loaded for a type that says so.
void ObjectFolder::CreatingInstance(ObjSelector *selector)
{
    if (selector->mDataLoaded != 1 && *(int *)&selector->GetDefinition()[0x60] != 0)
        ForceDataPreloadInline(selector, true);
    selector->mInstanceCount++;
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
        *definition = *mPetDefinition.mDefinition;
    else
        *definition = *mUserDefinition.mDefinition;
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

// Wii's name
static inline void ConvertToBackslash(StringBuffer &text)
{
    int length = text.length();
    for (int i = 0; i < length; i++) {
        if (((char *)text.buffer())[i] == '/')
            ((char *)text.buffer())[i] = '\\';
    }
}

void InitSkillLookup(); // 0x1BFF68

// 0x21BB20
void ObjectFolder::Init(const char *path, bool a)
{
    mFiles = new FileAllocator<QuickResFile>;
    field_0x670 = a;
    mGamePath.copy(path);
    mObjectsPath.copy(mGamePath);
    mObjectsPath.append("gamedata/objects/", -1);
    ConvertToBackslash(mGamePath);
    ConvertToBackslash(mObjectsPath);
    LoadDatabase();
    InitSkillLookup();
    for (SelectorHashIterator it = mSelectors.begin(); it != mSelectors.end(); ++it)
        AddNewGuid((*it)->GetGUID());
    mInitialized = 1;
    GlobalDispatchInline(0x89, 0);
}

// 0x21D1B0
void ObjectFolder::ReconSelector(ObjSelector **selector, ReconBuffer *buffer, bool a, int version)
{
    s16 index;
    int guid;
    if (version >= 0x2f && a) {
        if (!buffer->IsReading()) {
            index = (*selector)->field_0x9c;
            buffer->Recon16(&index, 1);
            return;
        }
        buffer->Recon16(&index, 1);
        *selector = 0;
        if (index >= 0 && (unsigned int)index < mSelectorGUIDs.size()) {
            guid = mSelectorGUIDs[index];
            ObjSelector *found = mSelectors.findItem(mSelectorGUIDs[index]);
            if (found)
                *selector = found;
        }
        if (*selector == 0) {
            int *it = eastl::find(mMissingTypes.begin(), mMissingTypes.end(), index);
            if (it != mMissingTypes.end())
                *selector = GetPlaceholder();
            else
                *selector = GetSelectorByGUIDInline(0xb54af253);
        }
        return;
    }
    if (buffer->IsWriting() || buffer->IsCounting())
        guid = (*selector)->GetGUID();
    buffer->Recon32(&guid, 1);
    if (buffer->IsReading())
        *selector = GetSelectorByGUIDInline(guid);
}

inline UserDataSaveLoad::UserDataSaveLoad() : mRelationshipId(0), mSimDescription(new CasSimDescription(false))
{
}

inline UserDataSaveLoad::~UserDataSaveLoad()
{
    if (mSimDescription)
        delete mSimDescription;
    mSimDescription = 0;
}

static inline const RelationshipTable *GetRelationshipRow(EGlobal &globals, u32 id)
{
    return globals.GetRelationshipTableRow(id);
}

// 0x21D9F8. Adds the selector of each character in the file.
void ObjectFolder::LoadUserData(iResFile *file)
{
    int count = file->Count(0x55736572);
    mLastUserNumber = 0;
    for (int i = 0; i < count; i++) {
        Memory::HandleNode *node = file->GetByIndex(0x55736572, i + 1, 0);
        if (node) {
            s16 id;
            file->GetID(node, &id);
            mLastUserNumber = id > mLastUserNumber ? id : mLastUserNumber;
            UserDataSaveLoad data;
            ReconLoadObject(&data, node, 0x55736572, 0);
            ObjSelector *selector = AddUserSelector(data.mRelationshipId, id, false);
            if (selector) {
                const RelationshipTable *row = GetRelationshipRow(_globals, data.mRelationshipId);
                if (row) {
                    selector->SetUserName(BString2(row->mFirstName));
                    selector->SetUserLastName(BString2(row->mLastName));
                } else {
                    selector->SetUserName(BString2(data.mSimDescription->firstName));
                    selector->SetUserLastName(BString2(data.mSimDescription->lastName));
                }
                selector->mSimDescription = new CasSimDescription(*data.mSimDescription);
                // Both ways lead to the same place: only the load of the state and the 2 are left.
                if (_pApp->mGameState == (OVERALL_GAME_STATE)2)
                    continue;
            }
        }
    }
}

// Wii: ObjSelResIDLessThan(ObjSelector *, ObjSelector *). 0x254930
bool ObjSelResIDLessThan(ObjSelector *a, ObjSelector *b)
{
    return a->mObjDefinition.mDefinition->mResourceID < b->mObjDefinition.mDefinition->mResourceID;
}

// 0x21DC98. The characters in the order of their files, with the picture of each that has one.
void ObjectFolder::SaveUserData(iResFile *file)
{
    SelectorHashIterator it;
    eastl::vector<ObjSelector *, eastl::allocator> users = eastl::allocator();
    for (it = mSelectors.begin(); it != mSelectors.end(); ++it) {
        ObjSelector *selector = *it;
        if (selector->GetSimDescription())
            users.push_back(selector);
    }
    int id = 1;
    int i = 0;
    eastl::sort(users.begin(), users.end(), ObjSelResIDLessThan);
    int count = users.size();
    for (; i < count; i++) {
        ObjSelector *selector = users[i];
        UserDataSaveLoad data;
        ThumbnailLoader thumbnail(selector);
        data.mRelationshipId = selector->GetGUID();
        CasSimDescription *description = selector->GetNonCostumedSimDescription();
        if (description)
            data.mSimDescription->CopyFrom(*description);
        ReconSaveObject(&data, file, 0x55736572, (s16)id, g_SaveFileVersion);
        u32 guid = selector->GetGUID();
        if (data.mSimDescription->field_0x80 != -1) {
            if (ReconSaveObject(&thumbnail, file, 0x74686d62, Globs::pNghResFile->GetResIDFromThumbID(data.mSimDescription->field_0x80),
                                g_SaveFileVersion) == 0)
                Globs::pNghResFile->StoreThumbGUID(data.mSimDescription->field_0x80, guid);
        }
        id++;
    }
}

// 0x21E950. Numbers the types that have an object, from 1, and saves the table.
void ObjectFolder::PrepareForModuleSave(iResFile *file)
{
    s16 index = 1;
    mSelectorGUIDs.clear();
    mSelectorGUIDs.push_back(0);
    SelectorHashIterator it;
    for (it = mSelectors.begin(); it != mSelectors.end(); ++it) {
        if ((*it)->mInstanceCount > 0) {
            (*it)->field_0x9c = index++;
            mSelectorGUIDs.push_back((*it)->GetGUID());
        } else {
            (*it)->field_0x9c = 0;
        }
    }
    ObjectSaveTypeTable table(this);
    ReconSaveObject(&table, file, 0x6f626a74, 0, 2);
}

// 0x21F470. The type attributes, by GUID. Those of a type that's gone are read and dropped.
void ObjectFolder::DoStream(ReconBuffer *buffer, int version)
{
    bool compressed = true;
    buffer->ReconBool(&compressed);
    if (compressed)
        buffer->EnableCompression();
    int count = mTypeAttrBlocks.size();
    buffer->ReconInt(&count, 1);
    u16 index = 0;
    for (int i = 0; i < count; i++) {
        int guid = 0;
        if (!buffer->IsReading())
            guid = mTypeAttrBlocks[index]->mGUID;
        buffer->Recon32(&guid, 1);
        if (buffer->IsReading() && !GetTypeAttrBlockInline(guid)) {
            int skipped = 0;
            buffer->ReconInt(&skipped, 1);
            if (skipped) {
                s16 *values = new s16[skipped];
                buffer->Recon16(values, skipped);
                delete[] values;
            }
            continue;
        }
        index++;
        ObjectTypeAttrBlock *block = GetTypeAttrBlockInline(guid);
        if (block) {
            int oldCount = block->mNumAttr;
            s16 *values = block->mAttrs;
            int newCount = oldCount;
            buffer->ReconInt(&newCount, 1);
            if (newCount > oldCount) {
                delete[] values;
                block->mNumAttr = newCount;
                values = new s16[newCount];
                block->mAttrs = values;
            }
            buffer->Recon16(values, newCount);
            for (int j = newCount; j < oldCount; j++)
                values[j] = 0;
        }
    }
}

// 0x21E440. The types in the lot's own table, by the numbers its objects are saved with.
void ObjectFolder::PrepareForModuleLoad(iResFile *file)
{
    s16 none = 0;
    SelectorHashIterator it;
    for (it = mSelectors.begin(); it != mSelectors.end(); ++it)
        (*it)->field_0x9c = none;
    mMissingTypes.clear();
    ObjectSaveTypeTable table(this);
    ReconLoadObject(&table, file, 0x6f626a74, 0, 0);
    mSelectorGUIDs.clear();
    mSelectorGUIDs.push_back(0);
    for (it = mSelectors.begin(); it != mSelectors.end(); ++it) {
        while ((u16)(*it)->field_0x9c >= mSelectorGUIDs.size())
            mSelectorGUIDs.push_back(0);
        mSelectorGUIDs[(*it)->field_0x9c] = (*it)->GetGUID();
    }
}

// Wii's names: the two rows of GlobalResFile for a new character's type.
extern const char *gTemplatePersonName; // 0x492890, "templateperson"
extern const char *gTemplatePetName;    // 0x492894

// Wii: ERQuickdata::FindRow<ObjDefinition>, a row's name, or 0.
static inline bool FindRowName(ERQuickdata *database, const void *row, const char **result)
{
    u32 index;
    const ERQTable *table = database->findRow(row, &index);
    if (table) {
        if (table->field_0x8)
            *result = table->field_0x8[index];
        return true;
    }
    *result = 0;
    return false;
}

// 0x21CD50. Every definition of every object file becomes a selector.
void ObjectFolder::LoadDatabase()
{
    _edithtreesetman.AddRefAll();
    mDatabase = _quickdataman.AddRef(0x0C33DB41, 0, 0);
    mNPCDatabase = _quickdataman.AddRef(0x2A2AF469, 0, 0);
    const ERQTable *files = mDatabase->GetTable("ResFile");
    const ERQTable *globalFiles = mDatabase->GetTable("GlobalResFile");
    const ERQTable *npcs = mNPCDatabase->GetTable("Sim::NPC");
    const GlobalResFile *global = (const GlobalResFile *)mDatabase->GetRow(globalFiles, "global");
    const ResFileRow *personFile = ((const GlobalResFile *)mDatabase->GetRow(globalFiles, gTemplatePersonName))->mFile;
    const ResFileRow *petFile = ((const GlobalResFile *)mDatabase->GetRow(globalFiles, gTemplatePetName))->mFile;
    u32 fileCount = files->count;
    mGlobalFile = mFiles->Get(global->mFile);
    u32 row = 0;
    FindRow(mDatabase, global->mFile, &row);
    sGlobNamespaceID = row ? row : 0xffffffff;
    row = 0;
    FindRow(mDatabase, personFile, &row);
    mUserNamespaceID = row ? row : 0xffffffff;
    row = 0;
    FindRow(mDatabase, petFile, &row);
    mPetNamespaceID = row ? row : 0xffffffff;
    for (u32 i = 0; i < fileCount; i++) {
        ResFileRow *file = &((ResFileRow *)files->rows)[i];
        int count = file->mObjDefinitions.size();
        const char *filename = files->field_0x8 ? files->field_0x8[i] : "?";
        ServiceNPCData *npc = 0;
        mFiles->Get(file);
        if (file->mNPCName)
            npc = (ServiceNPCData *)mNPCDatabase->GetRow(npcs, file->mNPCName);
        for (int j = 0; j < count; j++) {
            ObjDefinition *definition = file->mObjDefinitions[j];
            const char *name = 0;
            FindRowName(mDatabase, definition, &name);
            if (!name)
                name = filename;
            AddSelector(definition, name, filename, file, definition->mResourceID, npc);
        }
        if (personFile == file)
            mUserDefinition = *file->mObjDefinitions[0];
        else if (petFile == file)
            mPetDefinition = *file->mObjDefinitions[0];
    }
    _edithtreesetman.DelRefAll();
}

// 0x21FD00. ObjectFolder::GetNamespaceSelector, made the first time it is asked for. It has to go
// into a file of its own with EASTL_TREE_ITERATOR_OUT_OF_LINE before the include, because the
// game calls the map iterators' constructors here; the counts are from there.
// Not matched: 325 words for the game's 322, about 290 of them in line. Each map<int, int> made
// on the stack clears its count twice here, once by the frame's address and once by the map's;
// the game does it once and keeps the anchor's address in a register across the memset, which
// also shifts the registers after it. A tree constructor without the first clear gives 322
// words, 35 of them different, but RoomManager::ResetRoomManager needs both clears. Tried:
// the reset written out, through a local pointer to the anchor, and the two- and one-argument
// map constructors. Logic complete.
#ifdef NON_MATCHING
NamespaceSelector *ObjectFolder::GetNamespaceSelector(u32 namespaceID)
{
    if (namespaceID == 0xffffffff)
        return 0;
    NamespaceMap::iterator it;
    it = mNamespaces.find(namespaceID);
    if (it != mNamespaces.end())
        return &(*it).second;
    mNamespaces[namespaceID] = NamespaceSelector(namespaceID);
    return &mNamespaces[namespaceID];
}
#endif
