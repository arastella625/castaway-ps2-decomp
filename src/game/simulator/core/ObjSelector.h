#ifndef GAME_SIMULATOR_CORE_OBJSELECTOR_H
#define GAME_SIMULATOR_CORE_OBJSELECTOR_H

#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/PersistentData.h"
#include "game/simulator/objectdata/ObjectDataObjDefinition.h"

// What a Sim without a CAS description is, from cXPerson's IsMale, IsChild and IsBoar on Wii.
struct ServiceNPCData {
    int mGender; // 0x0  0 male
    int mType;   // 0x4  1 child, 5 boar
    u32 pad_0x8;
    u32 mShaderId; // 0xc  its picture (GetThumbnail). Name ours
    const u16 **mName; // 0x10  Wii: an ELocString. Name ours
};

// Wii: the table read through ObjSelector::GetFnTable. Only the slot InterpValue calls is
// declared; the ones before it keep it in place.
class ObjectFunctionTable {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual int LoadFromDataID(const class ObjectDataID &id);
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    // The tree ID at that entry point; 0 is none. The index is an int: cXObject::RunTree passes
    // its ObjEntryPoint without narrowing it, which this compiler always does for a short.
    virtual int HasFunction(int index);
    // The check tree there, 0 for none (TryFindFunctionalObject). Wii's name.
    virtual int GetCheckTreeID(int index);
};

// An object's type: the namespace IDs that a tree's ID range selects, its definition, and its
// function table. Only the fields the decompiled code reads.
// Wii: the object's TTAB. Only the slot PushAction and Interaction::GetEntry call.
class TreeTab {
public:
    virtual void Slot0();
    virtual int AddRef();
    virtual int Release();
    virtual void Slot3();
    virtual int LoadFromDataID(const class ObjectDataID &id);
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    // TreeTableQuickData's names.
    virtual int CountEntries();
    virtual void *GetNthEntry(int n);
    virtual void Slot15();
    virtual void *GetEntry(int index);
    virtual void Slot17();
    virtual void Slot18();
    virtual void *GetNthOrderedEntry(int n); // 19
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual s16 GetPrefixCheckTreeID() const; // 23  Wii's name
};

class ObjectFolder;
class ObjFnTable;

// Wii: TTAB_Tuning, two words of an ObjSelector and an array it owns. Nothing decompiled fills it.
class TTAB_Tuning {
public:
    int mCount;  // 0x0  name ours
    int *mData;  // 0x4  name and type ours

    TTAB_Tuning() : mCount(0), mData(0) {}
    ~TTAB_Tuning() { delete[] mData; }
};

class ObjSelector {
public:
    u32 field_0x0;         // 0x00
    u32 mNamespaceID;      // 0x04
    u32 mSemiNamespaceID;  // 0x08
    class Behavior *mBehavior; // 0x0c
    class Language *mLanguage; // 0x10  an XObjLang. Name ours
    const char *mName;     // 0x14  Wii: GetName
    const char *mFilename; // 0x18  the object file's path (GetShortFilename)
    ObjectDataObjDefinition mObjDefinition; // 0x1c  its definition is at 0x38. Name ours
    ConsoleAutoRefCount<TreeTab> mTreeTab;  // 0x3c  Wii: a ConsoleAutoRefCount<ITreeTable>
    class AnimTable *mAnimTables[8]; // 0x40  ObjectFolder::DeleteSelectorAnimLists
    // One for each of mAnimTables: the constructor clears both, and ResetAnimTables frees both.
    class AnimTable *field_0x60[8]; // 0x60
    ObjectFolder *mFolder; // 0x80

    u32 GetNamespaceID() const { return mNamespaceID; }
    // Wii: GetIsPerson, whether the definition is a Sim's.
    bool GetIsPerson(); // 0x1DA268
    int GetIsMultiTileSubObject(); // 0x1DA240
    int GetInitTreeVersion();      // 0x1DA288
    int GetMainTreeVersion();      // 0x1DA2F0
    u32 GetSemiNamespaceID() const { return mSemiNamespaceID; }
    s16 *GetDefinition() const { return (s16 *)mObjDefinition.mDefinition; }

    struct ResFileData *mResFileData; // 0x84  Wii: GetResFileData (CatalogResourceImpl::Load)
    TTAB_Tuning mTreeTabTuning; // 0x88  name ours
    ObjSelector *mMasterSelector; // 0x90  Wii: GetMasterSelector, filled on first use
    ConsoleAutoRefCount<ObjFnTable> mFnTable; // 0x94  made by GetFnTable on first use
    int mInstanceCount;    // 0x98  Wii: objects made from it; ObjectFolder::DeletingInstance
    s16 field_0x9c;        // 0x9c
    int field_0xa0;        // 0xa0  -1 at first
    int mInitTreeVersion;  // 0xa4  Wii: GetInitTreeVersion, -1 until asked
    int mMainTreeVersion;  // 0xa8  Wii: GetMainTreeVersion, -1 until asked
    int mFlags;            // 0xac  bit 1: GetNeedsReset; the high half is GetDefID
    class CatalogResource *mCachedCatalogResource; // 0xb0  Wii: GetCachedSelectorCatalogResource
    class BString2 *mUserName;     // 0xb4  made by SetUserName the first time
    class BString2 *mUserLastName; // 0xb8
    class CasSimDescription *mSimDescription; // 0xbc
    struct ServiceNPCData *mServiceNPC; // 0xc0  Wii: GetServiceNPC, read when there is no description
    class EResource *mThumbnail; // 0xc4  Wii: DestroyThumbnail
    class cXObject *mSimulatorPerson; // 0xc8  Wii: GetSimulatorPerson, the Sim GetThumbnail draws
    // EGlobal::LoadSelectorData sets the first to 1; ForceDataPreload counts a type as ready
    // when the second is 1. Names ours.
    int mDataRequested;    // 0xcc
    int mDataLoaded;       // 0xd0
    ObjSelector *mNext;    // 0xd4  the next selector in ObjectFolder's hash bucket

    ObjSelector();                  // 0x19E438
    ~ObjSelector();                 // 0x19E508
    bool IsPreloaded() const;       // 0x19E5D0  Wii's name

    // Wii's names: the object's file, opened when it isn't.
    class iResFile *loadFile();     // 0x1D9DC0
    class iResFile *GetFile() { return field_0x0 ? (class iResFile *)field_0x0 : loadFile(); }

    ObjectFunctionTable *GetFnTable();
    int GetGUID() const;
    bool TestFromSameFile(const ObjSelector *other) const; // 0x1D9E30, Wii's name
    // Wii: the object file's name without its folder and extension.
    void GetShortFilename(class StringBuffer *name);       // 0x1DA358
    // Wii: GetSimDescription, out of line on PS2 too (0x2455B8).
    void *GetSimDescription() const;
    class CasSimDescription *GetNonCostumedSimDescription() const; // 0x1DA4D8  Wii's name
    // Wii's names, by tNewAnimTableIndex: a table of the selector's own file, or of its
    // semi-global one, loaded on first use. ObjSelectorInline.h.
    inline class AnimTable *GetAnimTable(int index);
    inline class AnimTable *GetSemiAnimTable(int index);
    // Wii's names: the table for a kind of Sim (Neighbor::GetSimType).
    class AnimTable *GetAnimTableForSimType(PersistentData::tSimType type);     // 0x19EFD8
    class AnimTable *GetSemiAnimTableForSimType(PersistentData::tSimType type); // 0x19F0A8
    void ResetAnimTables();        // 0x1DA510  Wii's name
    s16 GetEffectiveTreeTableID(); // 0x1D9DF0  Wii's name
    void DestroyThumbnail(); // 0x1DA1E0  Wii's name
    // Wii's name. The caller gets a reference to the shader.
    bool GetThumbnail(class ERShader **shader); // 0x19E6C0
    void SetThumbnail(class ETexture *texture); // 0x19E910  Wii's name
    void GetSkinName(class EString &name, bool a) const; // 0x19EEB0  Wii's name
    void SetThumbnail(class ERShader *shader);  // 0x19EA60  Wii's name
    int GetCatalogRating(int which);            // 0x19EBA8  Wii's name
    // Wii's name; PS2's address in the name list (GameData::SaveSimDescriptionToNeighbor).
    void SetSimDescription(class CasSimDescription *description); // 0x1DA480
    // Wii: FromUserObject, a selector with a Sim description: a character, not an object.
    bool FromUserObject() { return GetSimDescription() != 0; }
    const char *GetName() const { return mName; }
    const class BString2 &GetUserName() const;        // 0x1D9F78, Wii's name
    const class BString2 &GetUserLastName() const;    // 0x1DA068
    void SetUserName(const class BString2 &name);     // 0x1D9FD8
    void SetUserLastName(const class BString2 &name); // 0x1DA0C8
    void GetUserFullName(class BString2 &name);       // 0x1DA130, Wii's name
    bool compare(int guid) const { return guid == GetGUID(); }
    // Wii keeps this as a function; cXObject::PostLoad inlines it.
    int GetNeedsReset() const { return (mFlags >> 1) & 1; }
    // Wii: SetNeedsReset, inlined on PS2 (ObjectSaveTypeTable::DoStream).
    void SetNeedsReset(bool reset)
    {
        mFlags &= ~2;
        if (reset)
            mFlags |= 2;
    }
    // Wii: GetDefID, the definition's resource ID: the word's high half, which PS2 reads with lh.
    s16 GetDefID() const { return mFlags >> 16; }
    // Wii's name; what the two bits say is open: 1 for a character (AddUserSelector), else 0.
    void SetLocation(int location) { mFlags = (mFlags & ~0xc) | (location << 2); }
    void SetDefID(s16 id) { mFlags = (mFlags & 0xffff) | (id << 16); } // Wii's name
    ObjSelector *GetMasterSelector();
    inline ObjSelector *GetMasterSelectorInline(); // XObjLang.h; most callers inline it
    class CatalogResource *GetSelectorCatalogResource(); // 0x19EDB0
    class TreeTab *GetTreeTab();
    int CountTypeAttributes();
    s16 *GetTypeAttributes();
    // Wii's names: the master selector's catalog strings, through a virtual of what 0x19EDB0
    // returns for it. The catalog entries read them with ELocString's operator.
    class ELocString GetSelectorCatalogName();        // 0x1D9EA0
    class ELocString GetSelectorCatalogDescription(); // 0x1D9EF8
};
STATIC_ASSERT(ObjSelector_size, sizeof(ObjSelector) == 0xd8);

#endif
