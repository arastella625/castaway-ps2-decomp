#ifndef GAME_SIMULATOR_OBJECTDATA_XOBJLANG_H
#define GAME_SIMULATOR_OBJECTDATA_XOBJLANG_H

#include "game/simulator/core2/BehaviorFinder.h"
#include "game/simulator/utility/StackString.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/utility/StringSet.h"

// A tree constant table. Wii: ObjectDataBehaviorConstants; slots run in Wii vtable order.
class ObjectDataBehaviorConstants : public IConsoleUnknown {
public:
    u16 mCount; // 0x04  the low 15 bits; the top one is a flag

    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    virtual void Slot10();
    virtual void SetValueCount(int count);
    virtual s16 GetValue(int index) const;

    int CountValues() const;
};

// Wii: AUTOPTR, owning a thing made by its class's CreateInstance.
template <class T>
class AUTOPTR {
public:
    T *mObject;

    AUTOPTR() : mObject(0) {}
    ~AUTOPTR() { Reset(); }
    void Reset()
    {
        T::DestroyInstance(mObject);
        mObject = 0;
    }
    void CreateInstance()
    {
        Reset();
        mObject = T::CreateInstance();
    }
    T *operator->() const { return mObject; }
};

// Wii: IObjectDataResource, what the data factory makes. Slot 3's name is ObjectDataBehaviorTree's.
class IObjectDataResource : public IConsoleUnknown {
public:
    virtual int GetFromDataID(const ObjectDataID &id);
    virtual int LoadFromDataID(const ObjectDataID &id);
};

// Wii: NamespaceSelector. What a namespace ID resolves to.
class EREdithTreeSet;

class NamespaceSelector {
public:
    // Wii: DataCache, one loaded resource.
    struct DataCache {
        u16 mID;                             // 0x0
        ConsoleAutoRefCount<IObjectDataResource> mObject; // 0x4
        int mUses;                           // 0x8  GetCacheItem drops the one with the fewest
    };
    typedef eastl::list<DataCache, eastl::allocator> CacheList;

    u32 mID;                  // 0x00
    bool field_0x4;           // 0x04  Wii: a byte
    CacheList mStringSets;    // 0x08
    CacheList mConstants;     // 0x14
    CacheList mSounds;        // 0x20
    // How often a string set couldn't be loaded, by its ID: once is enough not to try again.
    eastl::map<int, int, eastl::less<int>, eastl::allocator> field_0x2c; // 0x2c
    EREdithTreeSet *mTreeSet; // 0x48  the namespace's trees, a counted resource

    NamespaceSelector()
        : mID(0xffffffff), field_0x4(false), mStringSets(eastl::allocator()),
          mConstants(eastl::allocator()), mSounds(eastl::allocator()),
          field_0x2c(eastl::allocator()), mTreeSet(0)
    {
    }
    NamespaceSelector(u32 id)
        : mID(id), field_0x4(false), mStringSets(eastl::allocator()),
          mConstants(eastl::allocator()), mSounds(eastl::allocator()),
          field_0x2c(eastl::allocator()), mTreeSet(0)
    {
    }
    // Both are the compiler's own in the game; declared so that callers call its copies.
    NamespaceSelector(const NamespaceSelector &other); // 0x245B50
    ~NamespaceSelector();                              // 0x200DF0

    void FlushAllCaches();                            // 0x200F48  Wii's name
    EREdithTreeSet *GetTreeSetResource();             // 0x250800
    void SetTreeSetResource(EREdithTreeSet *treeSet); // 0x250808
    ObjectDataBehaviorConstants *GetBehaviorConstants(s16 id);
    // The same body where the game inlines it (GatherRelationshipLevelValues).
    ObjectDataBehaviorConstants *GetBehaviorConstantsInline(s16 id)
    {
        return (ObjectDataBehaviorConstants *)GetCacheItem(id, &mConstants, 0xebd8cab4, 3);
    }
    void *GetCacheItem(s16 id, void *cache, u32 type, int kind); // 0x2010F8  Wii: a CacheList & and a count
    StringSet *GetStringSet(s16 id) { return (StringSet *)GetCacheItem(id, &mStringSets, 0x6bc37bc5, 2); }
    // Wii: GetSoundInfo, inlined on PS2 (TryPlaySound).
    class SoundInfo *GetSoundInfo(s16 id)
    {
        return (class SoundInfo *)GetCacheItem(id, &mSounds, 0x6bf17876, 1);
    }
};

// Wii: SoundInfo, a sound resource of an object's namespace.
class SoundInfo : public IConsoleUnknown {
public:
    u32 pad_0x4[0x12];
    u32 mSoundEventID; // 0x4c  Wii: GetSoundEventID
};

class SelectorHashList;

// Wii: HashIterator<ObjSelector, int, 256>, a position in the list: the bucket, and the node in
// that bucket's chain. The end is bucket 256 with no node. The bodies are the Wii's; PS2
// inlines all of them (ObjectFolder::FreeUnusedData).
class SelectorHashIterator {
public:
    SelectorHashList *mList; // 0x00
    int mBucket;             // 0x04
    ObjSelector *mNode;      // 0x08

    SelectorHashIterator()
    {
        mBucket = 0;
        mNode = 0;
    }
    ObjSelector *&operator*() { return mNode; }
    // The rest of the chain, then the next bucket that isn't empty.
    inline SelectorHashIterator &operator++();
    bool operator==(const SelectorHashIterator &other) const
    {
        return mBucket == other.mBucket && mNode == other.mNode && mList == other.mList;
    }
    bool operator!=(const SelectorHashIterator &other) const { return !(*this == other); }
};

// Wii: HashList<ObjSelector, int, 256>. A find moves what it finds to the front of its bucket.
class SelectorHashList {
public:
    ObjSelector *mBuckets[256];

    // The first node of the first bucket that has one.
    SelectorHashIterator begin()
    {
        SelectorHashIterator it;
        it.mList = this;
        for (it.mBucket = 0; it.mBucket < 256; it.mBucket++) {
            if (it.mList->mBuckets[it.mBucket]) {
                it.mNode = it.mList->mBuckets[it.mBucket];
                break;
            }
        }
        return it;
    }
    SelectorHashIterator end()
    {
        SelectorHashIterator it;
        it.mList = this;
        it.mBucket = 256;
        return it;
    }

    int size()
    {
        int count = 0;
        for (int i = 0; i < 256; i++) {
            int length = 0;
            for (ObjSelector *node = mBuckets[i]; node; node = node->mNext)
                length++;
            count += length;
        }
        return count;
    }
    // A position at the selector with a GUID, the end when none has it.
    SelectorHashIterator find(const int &key)
    {
        unsigned int index = key & 0xff;
        ObjSelector *node = mBuckets[index];
        SelectorHashIterator it;
        it.mList = this;
        it.mBucket = index;
        while (node && !node->compare(key))
            node = node->mNext;
        if (node)
            it.mNode = node;
        else
            it.mBucket = 256;
        return it;
    }
    ObjSelector *findItem(const int &key)
    {
        unsigned int index = key & 0xff;
        ObjSelector *selector = mBuckets[index];
        ObjSelector *previous = 0;
        while (selector) {
            if (selector->compare(key)) {
                if (previous) {
                    previous->mNext = selector->mNext;
                    selector->mNext = mBuckets[index];
                    mBuckets[index] = selector;
                }
                break;
            }
            previous = selector;
            selector = selector->mNext;
        }
        return selector;
    }
    void clear()
    {
        for (int i = 0; i < 256; i++) {
            ObjSelector *node = mBuckets[i];
            if (node) {
                mBuckets[i] = 0;
                while (node)
                    node = node->mNext;
            }
        }
    }
    void addNode(ObjSelector *node)
    {
        unsigned int index = node->GetGUID() & 0xff;
        node->mNext = mBuckets[index];
        mBuckets[index] = node;
    }
    // Wii: removeNode, which unlinks a selector from its bucket. Inline on PS2
    // (ObjectFolder::DeleteUserSelectors).
    void removeNode(ObjSelector *node)
    {
        ObjSelector **bucket = &mBuckets[node->GetGUID() & 0xff];
        ObjSelector *previous = *bucket;
        if (node == previous) {
            *bucket = previous->mNext;
        } else if (previous) {
            ObjSelector *next;
            while ((next = previous->mNext) != 0 && next != node)
                previous = next;
            if (next)
                previous->mNext = node->mNext;
        }
    }
};

inline SelectorHashIterator &SelectorHashIterator::operator++()
{
    if (mNode) {
        // Through a local: storing mNext and testing it as one value keeps the second test below.
        ObjSelector *next = mNode->mNext;
        mNode = next;
        if (!next)
            mBucket++;
    }
    if (!mNode) {
        for (; mBucket < 256; mBucket++) {
            if (mList->mBuckets[mBucket]) {
                mNode = mList->mBuckets[mBucket];
                break;
            }
        }
    }
    return *this;
}

// Wii: ObjectTypeAttrBlock, the type attributes shared by every object of one type.
struct ObjectTypeAttrBlock {
    int mGUID;     // 0x00  Wii: GetGUID
    int mNumAttr;  // 0x04  Wii: GetNumAttr
    s16 *mAttrs;   // 0x08

    // A count of 0x7D00 or more (or a negative one) leaves the block empty.
    ObjectTypeAttrBlock(int guid, int numAttr); // 0x1D8900
    ~ObjectTypeAttrBlock();                     // 0x1D8958
    void Clear();                               // 0x1D89A8
};

// Wii: ObjectFolder, reached through a global on PS2.
class iResFile;

class ResFile;

// Wii: FileRec, an open file and its users.
struct FileRec {
    int mCount;      // 0x0  names ours
    iResFile *mFile; // 0x4
};

// Wii: FileList, the open files by the data they read from, with a count of users each.
class FileList {
public:
    typedef eastl::map<const ResFile *, FileRec, eastl::less<const ResFile *>, eastl::allocator> Files;
    Files mFiles; // 0x00  name ours

    FileList() : mFiles(eastl::less<const ResFile *>(), eastl::allocator()) {}
    iResFile *Find(const struct ResFileData *data); // 0x262368
    void AddRef(iResFile *file);                    // 0x260080
    bool ReleaseRef(iResFile *file);                // 0x2623D0, true when that was the last user
};

// Wii: FileAllocator<QuickResFile>, which opens a file the first time it is asked for.
template <class T>
class FileAllocator : public FileList {
public:
    // Wii's names.
    Files::const_iterator begin() { return mFiles.begin(); }
    Files::const_iterator end() { return mFiles.end(); }
    unsigned int size() { return mFiles.mnSize; }
    inline T *Get(const struct ResFileData *data); // FileAllocator.h
    inline bool Release(T *file);
};

class ObjectFolder : public BehaviorFinder, public Commander {
public:
    ObjectFolder();          // 0x21B3E8
    virtual ~ObjectFolder(); // the Commander part's slot (Globs::Shutdown), not written yet
    void Init(const char *path, bool a);  // 0x21BB20  Wii's name
    void Destroy();                       // 0x21BE50  Wii's name
    void LoadDatabase();                  // 0x21CD50  Wii's name
    void LoadUserData(iResFile *file);    // 0x21D9F8  Wii's name
    // Wii's name. Streams a selector: as its place in the object files' lists, or as a GUID in
    // an old save and for a character.
    void ReconSelector(ObjSelector **selector, class ReconBuffer *buffer, bool a, int version); // 0x21D1B0
    // Wii: PrepareForModuleSave, called before ObjectModule streams the objects.
    void PrepareForModuleSave(class iResFile *file); // 0x21E950
    // Wii: told when an object resource file opens and closes (ObjResFile::Open and its
    // destructor). Both are empty on PS2.
    void DoStream(class ReconBuffer *buffer, int version); // 0x21F470  Wii's name
    void ClearAllCaches();                // 0x21F9B8
    void CreatingResFile(iResFile *file); // 0x254AE8
    void DeletingResFile(iResFile *file); // 0x254AF0
    // Wii: the open resource file with this namespace ID (IFFSlotDescList::SaveDataByID).
    iResFile *GetFileByID(u32 id);         // 0x21D8E8
    u32 pad_0x14[0xe];          // 0x014
    int mInitialized;           // 0x04c  name ours
    FileAllocator<class QuickResFile> *mFiles; // 0x050  name ours
    SelectorHashList mSelectors; // 0x054
    iResFile *mGlobalFile;      // 0x454  the file with the global trees; name ours
    StackString<260> mObjectsPath;  // 0x458  mGamePath with "gamedata/objects". Names ours
    StackString<260> mGamePath;     // 0x564
    int field_0x670;            // 0x670  leaves out the types with ObjDefinition::field_0x20 (AddSelector)
    eastl::vector<ObjectTypeAttrBlock *, eastl::allocator> mTypeAttrBlocks; // 0x674  Wii 0xC6C
    // The GUIDs that ObjSelector's field_0x9c numbers, and the numbers whose type is gone: those
    // load as the placeholder (ReconSelector). Names ours.
    eastl::vector<int, eastl::allocator> mSelectorGUIDs; // 0x684
    eastl::vector<int, eastl::allocator> mMissingTypes;  // 0x694
    u32 pad_0x6a4[0x9];         // 0x6a4
    ERQuickdata *mDatabase;     // 0x6c8  Wii: GetObjectsDatabase()
    ERQuickdata *mNPCDatabase;  // 0x6cc  with the table of Sim3NPC rows. Name ours
    // The files "template_person" and "template_pet", and the definitions a new character of each
    // kind starts as (AddUserSelector). Names ours.
    u32 mUserNamespaceID;       // 0x6d0
    u32 mPetNamespaceID;       // 0x6d4
    ObjectDataObjDefinition mUserDefinition; // 0x6d8
    ObjectDataObjDefinition mPetDefinition;  // 0x6f8
    s16 mLastUserNumber;        // 0x718  CreateNewUserSelector counts it up; name ours
    typedef eastl::map<u32, NamespaceSelector, eastl::less<u32>, eastl::allocator> NamespaceMap;
    NamespaceMap mNamespaces; // 0x71c  name ours
    u32 field_0x738;          // 0x738  the constructor clears it

    // Wii: GetTreeTable, which loads a selector's tree table.
    void GetTreeTable(ObjSelector *selector);
    ObjectTypeAttrBlock *GetTypeAttrBlock(int guid); // 0x254B98
    // DoStream inlines it.
    ObjectTypeAttrBlock *GetTypeAttrBlockInline(int guid)
    {
        for (ObjectTypeAttrBlock **it = mTypeAttrBlocks.begin(); it != mTypeAttrBlocks.end(); ++it) {
            if ((*it)->mGUID == guid)
                return *it;
        }
        return 0;
    }
    ObjSelector *GetMasterSelector(ObjSelector *selector); // 0x254718

    // The game has this both inline (SetToNext, TestObjectType) and as a function (0x254590,
    // the item classes' MakeObject), so the inline body has its own name.
    ObjSelector *GetSelectorByGUIDInline(int guid) { return mSelectors.findItem(guid); }
    ObjSelector *GetSelectorByGUID(int guid);
    // Wii's names, from UISimulatorSupport's two callers.
    int CountSelectors();                               // 0x254538
    ObjSelector *GetNextSelector(ObjSelector *selector); // 0x21B880, the first one for null
    ObjSelector *GetLeadSelector(ObjSelector *selector);          // 0x21BA08  Wii's name
    void OpenResFile(ObjSelector *selector);                      // 0x254858  Wii's name
    ObjSelector *GetNthSubSelector(ObjSelector *selector, int n); // 0x254638

    NamespaceSelector *GetNamespaceSelector(u32 namespaceID); // 0x21FD00
    ObjSelector *GetPlaceholder(); // 0x254AF8  Wii's name; PS2 by cXObject::PostLoad
    void PrepareForModuleLoad(iResFile *file);              // 0x21E440
    // Wii: GetNextSelector, the selector after this one in hash order; the first for 0.
    // Wii: FreeUnusedData and ForceDataPreload, the preload primitive's two operations.
    void FreeUnusedData();                                   // 0x21EC60
    int ForceDataPreload(ObjSelector *selector, bool a);     // 0x21E218

    // Wii's names.
    ObjSelector *CreateNewUserSelector(bool a);                   // 0x254948
    // Wii's names: the GUIDs in use, a hash set at 0x6a4.
    bool GuidAlreadyExists(int guid);                             // 0x21D468
    void AddNewGuid(int guid);                                    // 0x21D548
    // Wii: AddSelector, for one definition of an object file. False when the type is left out.
    bool AddSelector(ObjDefinition *definition, const char *name, const char *filename,
                     struct ResFileData *data, s16 id, struct ServiceNPCData *npc); // 0x21CA30
    ObjSelector *AddUserSelector(int guid, s16 number, bool pet); // 0x21C5A0
    int RemoveSelector(ObjSelector *selector);                    // 0x21E058
    void DeleteUserSelectors();                                   // 0x21EE60
    void DestroySelector(ObjSelector *selector);                  // 0x21C338
    void DeleteSelectorAnimLists();                               // 0x21F158
    void DeletingInstance(ObjSelector *selector);                 // 0x254AB8
    // Wii's name, by cXObject's constructor: asks for the type's data when it isn't loaded.
    void CreatingInstance(ObjSelector *selector);                 // 0x21E318
    void forceDataPreload(ObjSelector *selector, bool a);         // 0x2549C0
    inline void ForceDataPreloadInline(ObjSelector *selector, bool a); // its body
    // The nth part of the selector's multi-tile object, from 0 and without the master, or
    // null. Name ours.
    void UnloadData(ObjSelector *selector);                       // 0x21F340
    u32 GetSemiGlobalID(u32 namespaceID);                         // 0x2547E0
    int Save(iResFile *file);                                     // 0x254BD8
    void SaveUserData(iResFile *file);                            // 0x21DC98  Wii's name (Neighborhood::Save)
    int Load(iResFile *file);                                     // 0x254C00
};

extern ObjectFolder *gObjectFolder;

inline ObjectFolder *GetObjectFolder()
{
    return gObjectFolder;
}

inline ObjSelector *ObjSelector::GetMasterSelectorInline()
{
    if (mMasterSelector == 0)
        mMasterSelector = mFolder->GetMasterSelector(this);
    return mMasterSelector;
}

inline ObjectDataBehaviorConstants *Behavior::GetConstants(s16 id, ObjectDataBehaviorConstants **constants)
{
    u32 namespaceID = GetResFileID(id);
    *constants = GetObjectFolder()->GetNamespaceSelector(namespaceID)->GetBehaviorConstants(id);
    if (*constants)
        (*constants)->AddRef();
    return *constants;
}

// Wii: XObjLang, the Language of an object's trees. The names it was meant to give are all empty
// on both builds. Slots in the Wii vtable's order (0x4B7178).
class XObjLang : public Language {
public:
    ObjSelector *mSelector; // 0x04

    XObjLang(ObjSelector *selector);                                            // 0x1E4D78
    virtual ~XObjLang();                                                        // 0x1DC498
    virtual void GetTreeTypeName(int type, StringBuffer &name);                 // 0x1E4D48
    virtual void GetNodeText(Behavior *behavior, s16 treeID, const BehaviorNode *node,
                             StringBuffer &text);                               // 0x1E4D50
    virtual void GetPrimName(s16 primitive, StringBuffer &name);                // 0x1E4D58
    virtual int CountPrimitives();                                              // 0x1E4D68
    virtual int IsSingleExit(const BehaviorNode *node);                         // 0x1E4D60
    virtual int GetSwizzler();                                                  // 0x1E4D70

    // Wii: GetConstantsID picks the table and index out of a packed operand.
    static int GetConstantsID(s16 packed, s16 *tableID, int *index);
};

#endif
