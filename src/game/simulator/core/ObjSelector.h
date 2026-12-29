#ifndef GAME_SIMULATOR_CORE_OBJSELECTOR_H
#define GAME_SIMULATOR_CORE_OBJSELECTOR_H

#include "common/types.h"

// What a Sim without a CAS description is, from cXPerson's IsMale, IsChild and IsBoar on Wii.
struct ServiceNPCData {
    int mGender; // 0x0  0 male
    int mType;   // 0x4  1 child, 5 boar
};

// Wii: the table read through ObjSelector::GetFnTable. Only the slot InterpValue calls is
// declared; the ones before it keep it in place.
class ObjectFunctionTable {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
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
    // The tree ID at that entry point; 0 is none. The index is an int: cXObject::RunTree passes
    // its ObjEntryPoint without narrowing it, which this compiler always does for a short.
    virtual int HasFunction(int index);
};

// An object's type: the namespace IDs that a tree's ID range selects, its definition, and its
// function table. Only the fields the decompiled code reads.
// Wii: the object's TTAB. Only the slot PushAction and Interaction::GetEntry call.
class TreeTab {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual int Release();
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
    // TreeTableQuickData's names.
    virtual int CountEntries();
    virtual void *GetNthEntry(int n);
    virtual void Slot15();
    virtual void *GetEntry(int index);
};

class ObjectFolder;

class ObjSelector {
public:
    u32 field_0x0;         // 0x00
    u32 mNamespaceID;      // 0x04
    u32 mSemiNamespaceID;  // 0x08
    class Behavior *mBehavior; // 0x0c
    u8 pad_0x10[8];        // 0x10
    const char *mFilename; // 0x18  the object file's path (GetShortFilename)
    u8 pad_0x1c[0x1c];     // 0x1c
    s16 *mDefinition;      // 0x38
    TreeTab *mTreeTab;     // 0x3c  Wii: a ConsoleAutoRefCount<ITreeTable>
    class AnimTable *mAnimTables[8]; // 0x40  ObjectFolder::DeleteSelectorAnimLists
    u8 pad_0x60[0x20];     // 0x60
    ObjectFolder *mFolder; // 0x80

    u32 GetNamespaceID() const { return mNamespaceID; }
    // Wii: GetIsPerson, whether the definition is a Sim's.
    bool GetIsPerson(); // 0x1DA268
    int GetIsMultiTileSubObject(); // 0x1DA240
    int GetInitTreeVersion();      // 0x1DA288
    int GetMainTreeVersion();      // 0x1DA2F0
    u32 GetSemiNamespaceID() const { return mSemiNamespaceID; }
    s16 *GetDefinition() const { return mDefinition; }

    struct ResFileData *mResFileData; // 0x84  Wii: GetResFileData (CatalogResourceImpl::Load)
    u8 pad_0x88[0x8];      // 0x88
    ObjSelector *mMasterSelector; // 0x90  Wii: GetMasterSelector, filled on first use
    // 0x94: Wii's ConsoleAutoRefCount<ObjFnTable>, made by GetFnTable on first use. A plain
    // pointer here, so the class keeps its implicit destructor; GetFnTable writes out the
    // smart pointer's assignment.
    class ObjFnTable *mFnTable;
    int mInstanceCount;    // 0x98  Wii: objects made from it; ObjectFolder::DeletingInstance
    u8 pad_0x9c[8];        // 0x9c
    int mInitTreeVersion;  // 0xa4  Wii: GetInitTreeVersion, -1 until asked
    int mMainTreeVersion;  // 0xa8  Wii: GetMainTreeVersion, -1 until asked
    int mFlags;            // 0xac  bit 1: GetNeedsReset; the high half is GetDefID
    class CatalogResource *mCachedCatalogResource; // 0xb0  Wii: GetCachedSelectorCatalogResource
    class BString2 *mUserName;     // 0xb4  made by SetUserName the first time
    class BString2 *mUserLastName; // 0xb8
    class CasSimDescription *mSimDescription; // 0xbc
    struct ServiceNPCData *mServiceNPC; // 0xc0  Wii: GetServiceNPC, read when there is no description
    class EResource *mThumbnail; // 0xc4  Wii: DestroyThumbnail
    u32 pad_0xc8;          // 0xc8
    // EGlobal::LoadSelectorData sets the first to 1; ForceDataPreload counts a type as ready
    // when the second is 1. Names ours.
    int mDataRequested;    // 0xcc
    int mDataLoaded;       // 0xd0
    ObjSelector *mNext;    // 0xd4  the next selector in ObjectFolder's hash bucket

    ObjectFunctionTable *GetFnTable();
    int GetGUID() const;
    bool TestFromSameFile(const ObjSelector *other) const; // 0x1D9E30, Wii's name
    // Wii: the object file's name without its folder and extension.
    void GetShortFilename(class StringBuffer *name);       // 0x1DA358
    // Wii: GetSimDescription, out of line on PS2 too (0x2455B8).
    void *GetSimDescription() const;
    void DestroyThumbnail(); // 0x1DA1E0  Wii's name
    void SetThumbnail(class ETexture *texture); // 0x19E910  Wii's name
    void GetSkinName(class EString &name, bool a) const; // 0x19EEB0  Wii's name
    void SetThumbnail(class ERShader *shader);  // 0x19EA60  Wii's name
    int GetCatalogRating(int which);            // 0x19EBA8  Wii's name
    // Wii's name; PS2's address in the name list (GameData::SaveSimDescriptionToNeighbor).
    void SetSimDescription(class CasSimDescription *description); // 0x1DA480
    // Wii: FromUserObject, a selector with a Sim description: a character, not an object.
    bool FromUserObject() { return GetSimDescription() != 0; }
    // Wii: GetName, the string at +0x14.
    const char *GetName() const { return *(const char *const *)&pad_0x10[4]; }
    const class BString2 &GetUserName() const;        // 0x1D9F78, Wii's name
    const class BString2 &GetUserLastName() const;    // 0x1DA068
    void SetUserName(const class BString2 &name);     // 0x1D9FD8
    void SetUserLastName(const class BString2 &name); // 0x1DA0C8
    void GetUserFullName(class BString2 &name);       // 0x1DA130, Wii's name
    bool compare(int guid) const { return guid == GetGUID(); }
    // Wii keeps this as a function; cXObject::PostLoad inlines it.
    int GetNeedsReset() const { return (mFlags >> 1) & 1; }
    // Wii: GetDefID, the definition's resource ID: the word's high half, which PS2 reads with lh.
    s16 GetDefID() const { return mFlags >> 16; }
    void GetThumbnail(class ERShader **shader); // 0x19E6C0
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

#endif
