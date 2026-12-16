#ifndef GAME_SIMULATOR_OBJECTDATA_XOBJLANG_H
#define GAME_SIMULATOR_OBJECTDATA_XOBJLANG_H

#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/ObjSelector.h"

// A tree constant table. Wii: ObjectDataBehaviorConstants; slots run in Wii vtable order.
class ObjectDataBehaviorConstants : public IConsoleUnknown {
public:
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

// Wii: StringSet, an STR# resource.
class StringSet : public IConsoleUnknown {
public:
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    virtual int GetStringCount(int language);
    virtual void Slot14();
    virtual const char *GetString(int index, int language);
    virtual ELocString GetLocString(int index);
    virtual void Slot17();
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual int LoadRes(u32 resFile, s16 id); // MotiveCurveSet::LoadFromFile; name from Wii's QuickStringSet
    virtual int Load(u32 namespaceID, s16 id);

    static StringSet *CreateInstance();
    static void DestroyInstance(StringSet *strings);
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

// Wii: NamespaceSelector. What a namespace ID resolves to.
class EREdithTreeSet;

class NamespaceSelector {
public:
    u8 pad_0x0[0x48];
    EREdithTreeSet *mTreeSet; // 0x48  the namespace's trees, a counted resource

    EREdithTreeSet *GetTreeSetResource();             // 0x250800
    void SetTreeSetResource(EREdithTreeSet *treeSet); // 0x250808
    ObjectDataBehaviorConstants *GetBehaviorConstants(s16 id);
    void *GetCacheItem(s16 id, void *cache, u32 type, int kind);
    StringSet *GetStringSet(s16 id) { return (StringSet *)GetCacheItem(id, (char *)this + 8, 0x6bc37bc5, 2); }
    // Wii: GetSoundInfo, inlined on PS2 (TryPlaySound).
    class SoundInfo *GetSoundInfo(s16 id)
    {
        return (class SoundInfo *)GetCacheItem(id, (char *)this + 0x20, 0x6bf17876, 1);
    }
};

// Wii: SoundInfo, a sound resource of an object's namespace.
class SoundInfo : public IConsoleUnknown {
public:
    u32 pad_0x4[0x12];
    u32 mSoundEventID; // 0x4c  Wii: GetSoundEventID
};

// Wii: HashList<ObjSelector, int, 256>. A find moves what it finds to the front of its bucket.
class SelectorHashList {
public:
    ObjSelector *mBuckets[256];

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
};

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

class ObjectFolder {
public:
    // Wii: told when an object resource file opens and closes (ObjResFile::Open and its
    // destructor). Both are empty on PS2.
    void ClearAllCaches();                // 0x21F9B8
    void CreatingResFile(iResFile *file); // 0x254AE8
    void DeletingResFile(iResFile *file); // 0x254AF0
    // Wii: the open resource file with this namespace ID (IFFSlotDescList::SaveDataByID).
    iResFile *GetFileByID(u32 id);         // 0x21D8E8
    u32 pad_0x0[0x15];          // 0x000
    SelectorHashList mSelectors; // 0x054
    u32 pad_0x454[0x88];        // 0x454
    eastl::vector<ObjectTypeAttrBlock *, eastl::allocator> mTypeAttrBlocks; // 0x674  Wii 0xC6C
    u32 pad_0x684[0x11];        // 0x684
    ERQuickdata *mDatabase;     // 0x6c8  Wii: GetObjectsDatabase()

    // Wii: GetTreeTable, which loads a selector's tree table.
    void GetTreeTable(ObjSelector *selector);
    ObjectTypeAttrBlock *GetTypeAttrBlock(int guid); // 0x254B98
    ObjSelector *GetMasterSelector(ObjSelector *selector); // 0x254718

    // The game has this both inline (SetToNext, TestObjectType) and as a function (0x254590,
    // the item classes' MakeObject), so the inline body has its own name.
    ObjSelector *GetSelectorByGUIDInline(int guid) { return mSelectors.findItem(guid); }
    ObjSelector *GetSelectorByGUID(int guid);

    NamespaceSelector *GetNamespaceSelector(u32 namespaceID); // 0x21FD00
    ObjSelector *GetPlaceholder(); // 0x254AF8  Wii's name; PS2 by cXObject::PostLoad
    void PrepareForModuleLoad(iResFile *file);              // 0x21E440
    // Wii: GetNextSelector, the selector after this one in hash order; the first for 0.
    ObjSelector *GetNextSelector(ObjSelector *selector);     // 0x21B880
    // Wii: FreeUnusedData and ForceDataPreload, the preload primitive's two operations.
    void FreeUnusedData();                                   // 0x21EC60
    int ForceDataPreload(ObjSelector *selector, bool a);     // 0x21E218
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

// Wii: GetConstantsID picks the table and index out of a packed operand.
class XObjLang {
public:
    static int GetConstantsID(s16 packed, s16 *tableID, int *index);
};

#endif
