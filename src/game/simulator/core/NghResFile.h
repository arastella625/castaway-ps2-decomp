#ifndef GAME_SIMULATOR_CORE_NGHRESFILE_H
#define GAME_SIMULATOR_CORE_NGHRESFILE_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"

#include "game/simulator/core/MemoryCardCache.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/utility/StackString.h"

// One resource in a type's list (Wii: NghResFile::NghResFileWriteInfo; FindListByResType returns
// the list's head). Field names ours. The constructor and destructor are inline on PS2 (Add).
struct NghResNode {
    NghResNode *mNext;         // 0x00
    Memory::HandleNode *mData; // 0x04  what GetByID returns
    u16 mID;                   // 0x08

    NghResNode()
    {
        mNext = 0;
        mData = 0;
        mID = 0;
    }
    ~NghResNode()
    {
        Memory::HFree(mData);
        mData = 0;
        mNext = 0;
    }
};

class NghLayout;
class EFile;
extern NghLayout s_nghLayout11; // 0x510860

// Wii: NghResFile, the neighbourhood's resources. Its vtable is 0x4BC170.
class NghResFile : public iResFile {
public:
    // Wii: RegistryID, SectionID and SaveRecord. The save file has room for data that other parts
    // of the game register functions for. Section IDs are four-character codes.
    enum RegistryID { kRegistryNone = 0 };
    enum SectionID { kSectionNone = 0 };
    // A block and its size: SectionLoadViaRegistry is given what was read. Field names ours.
    struct SaveRecord {
        u32 mSize;  // 0x0
        void *mData; // 0x4

        SaveRecord()
        {
            mSize = 0;
            mData = 0;
        }
    };
    typedef void (*SaveFn)(SectionID section, SaveRecord &record);
    typedef void (*LoadFn)(SectionID section, const SaveRecord &record);
    // Wii: RegistryNode. Field names ours.
    struct RegistryNode {
        u32 mID;              // 0x00
        SaveFn mSave;         // 0x04
        LoadFn mLoad;         // 0x08
        LoadFn mSaveComplete; // 0x0c

        RegistryNode()
        {
            mID = 0;
            mSave = 0;
            mLoad = 0;
            mSaveComplete = 0;
        }
        RegistryNode(u32 id, SaveFn save, LoadFn load, LoadFn saveComplete)
        {
            mID = id;
            mSave = save;
            mLoad = load;
            mSaveComplete = saveComplete;
        }
    };

    u32 field_0x10;
    StringBuffer mFileName;  // 0x14  Wii: GetFileName copies it out
    char mFileNameBuffer[0x104]; // 0x1c
    eastl::vector<RegistryNode, eastl::allocator> mRegistry; // 0x120
    // The resource lists, one per type: FindListByResType picks the array by which table the
    // type is in. The house lists are per house. Wii 0x42C to 0x438. Names ours.
    int mHouse;                  // 0x130
    NghResNode **mNghLists;      // 0x134
    NghResNode ***mHouseLists;   // 0x138
    NghResNode **mUserLists;     // 0x13c
    NghResNode *mCurrent;    // 0x140  GetID reads it whatever the handle (Wii 0x43C)
    MemoryCardCache *mCache; // 0x144
    u32 *mThumbnails;        // 0x148  s_nNumThumbnails GUIDs; reset clears them (Wii 0x444)
    NghLayout *mLayout;      // 0x14c
    bool mStoreChecksum;     // 0x150
    bool field_0x154;        // 0x154

    NghResFile();                                                   // 0x252660
    void Init();                                                    // 0x208208
    // Houses count from 1 here, and mHouse from 0.
    void SetCurrentHouse(u32 house);                                // 0x252978
    void SetCurrentHouseInline(u32 house) { mHouse = house - 1; }  // ReadHostSection inlines it
    void FlushHouseData(u32 house) const;                           // 0x252988
    // Without `all`, only the User resources go: the thumbnails stay.
    void FlushCharacterData(bool all);                              // 0x252A98
    void FlushNeighborData();                                       // 0x252BF8
    inline void FlushCharacterDataInline(bool all); // FlushAllData inlines both
    inline void FlushNeighborDataInline();
    // The thumbnail's resource ID, from 1, or 0 when there is none with that GUID.
    u16 GetResIDFromThumbGUID(u32 guid) const;                      // 0x252D00
    // Wii's names, inlined on PS2 (ObjectFolder::SaveUserData).
    s16 GetResIDFromThumbID(int thumb) { return thumb + 1; }
    void StoreThumbGUID(u32 thumb, u32 guid) { mThumbnails[thumb] = guid; }
    void FlushHouseContents(u32 house) const;                       // 0x20BE20
    int SaveHouseContents(u32 house, void *buffer);                 // 0x20B598  Wii's name
    // Wii's names, inlined on PS2: NghResFileSave.cpp.
    static inline int CalculateDataSizeForList(NghResNode *node, int &count);
    inline void WriteList(char *block, u32 type, u32 *&types, u32 *&offsets, u32 *&lengths, u16 *&indices,
                          u32 &offset, u32 &headerSize);
    // Wii: GetCurrentHouse, inlined on PS2 (SaveToMemoryCardCache): mHouse counted from 1.
    u32 GetCurrentHouse() const { return mHouse + 1; }
    int LoadHouseContents(u32 house, void *buffer, bool a);         // 0x20B040
    void FlushAllHouseContents();                                   // 0x252D50
    inline void FlushAllHouseContentsInline(); // LoadFromMemoryCardCache inlines it
    // Wii's names. Each section is read from the memory card cache; 1 is success.
    void FlushSection(u32 section);                                 // 0x2087A0
    int ReadHostSection(void *buffer, bool a);                      // 0x209438
    int ReadBothSection(void *buffer, bool a);                      // 0x2098B8
    int ReadThumbSection(void *buffer, bool a);                     // 0x209B08
    // One thumbnail of the section, already read; `a` as in the others.
    int ReadThumbSubSection(void *section, int index, bool a);      // 0x209C58
    // Wii's name. A new block with the header and the data unpacked, or null when the checksum
    // or the version is wrong.
    NghResFileSectionHeader *DecompressSection(NghResFileSectionHeader *section, bool a); // 0x209048
    inline bool IsSectionLoaded(u32 section) const; // Wii's name; NghResFileRead.cpp
    // Wii's names. A section's data starts with four tables of `count` entries.
    u32 *GetTableResArray(void *data) { return (u32 *)data; }
    u32 *GetStartOffsetArray(void *data, u32 count) { return GetTableResArray(data) + count; }
    u32 *GetChunkLengthArray(void *data, u32 count) { return GetStartOffsetArray(data, count) + count; }
    u16 *GetResIndexArray(void *data, u32 count) { return (u16 *)(GetChunkLengthArray(data, count) + count); }
    // Wii's names. 0 when it worked, else a negative error.
    int LoadFromFile(const char *name);                             // 0x20C890
    int SaveToFileInMemoryBlocks(const char *name);                 // 0x20C390
    // Wii's name. 1 on success; `a` as in the others.
    // Wii's name. Replaces this file's house with one of another file's, or of its own.
    int CopyHouse(int house, NghResFile &from, int fromHouse);      // 0x20E430
    void SetLayout(NghLayout *layout);                              // 0x20C0B8  Wii's name
    // Wii's names. The header's version, from the start of the file's first section.
    inline int ReadNghVersion(EFile *file) const;
    int CopyDefaultNghToCache_Version11(EFile *file);               // 0x20D038
    int ConvertDefaultNghToVersion11(EFile *file);                  // 0x20D700
    int LoadFromMemoryCardCache();                                  // 0x20E2D8
    // Wii's names. Each section is written to the memory card cache; 1 is success.
    // Reads `size` bytes at `offset` of the save into a new block (MainHeap, aligned to 0x40),
    // from the file while field_0x10 is 1, else from the memory card cache, which sets `cached`.
    // Null when it fails.
    char *ReadSection(u32 offset, u32 size, bool &cached, EMC_OpStatus &status); // 0x208E08
    int WriteHostSection(void *buffer);                             // 0x209DC8
    int WriteBothSection(void *buffer);                             // 0x20A4F8
    // One thumbnail; the two counts are the caller's, zeroed first.
    int WriteThumbSubSection(void *buffer, int index, u32 &a, u32 &b); // 0x20AD48
    // Wii: WriteThumbSection, inlined on PS2 (SaveToMemoryCardCache).
    inline int WriteThumbSectionInline(void *buffer);
    int SaveToMemoryCardCache();                                    // 0x20CC00
    static const char *s_saveFileName;                              // 0x492654
    static const char *s_configFileName;                            // 0x492658
    static const char s_ValidationValue[16];                        // 0x4B9DB0  "VALID SAVE GAME"
    // Wii's names. The second section of a save on a card holds that text once the save is whole.
    int ValidateSaveGame(const char *name, const MemoryDevicePort_t &port, bool valid) const; // 0x209168
    static int IsSaveGameValid(const char *name, const MemoryDevicePort_t &port, bool &valid); // 0x2092C0
    bool AreHouseContentsLoaded(u32 house) const;                   // 0x252DB8
    // The same, inlined (SaveToMemoryCardCache).
    bool AreHouseContentsLoadedInline(u32 house) const { return mHouseLists[house - 1][2] != 0; }
    void GetDefaultNghPath(const char *name, StackString<260> &path) const; // 0x252DE0
    // False when the ID is already there.
    bool RegisterSection(RegistryID id, SaveFn save, LoadFn load, LoadFn saveComplete); // 0x252E78
    inline bool FindNodeInRegistry(RegistryID id, RegistryNode &node);
    void SectionSaveViaRegistry(RegistryID id, SectionID section, SaveRecord &record);  // 0x252F38
    void SaveCompleteViaRegistry(RegistryID id, SectionID section, SaveRecord &record); // 0x253008
    void SectionLoadViaRegistry(RegistryID id, SectionID section, SaveRecord &record);  // 0x2530D8
    void SetStoreChecksum(bool store);                              // 0x2531A8
    static void ResetChecksums();                                   // 0x2531B0
    MemoryCardCache *GetMemoryCardCache();                          // 0x20E748
    void FlushAllData();                                            // 0x207E10
    NghLayout *GetLayout() { return mLayout; }
    static u32 m_uBothSectionChecksum;     // 0x4927B0
    static u32 m_uLastBothSectionChecksum; // 0x4927B4

    virtual ~NghResFile();                      // 0x207A80
    void reset();                               // 0x2083E8
    // Wii: DeleteList, inlined on PS2 (reset).
    static inline void DeleteList(NghResNode *node);
    inline void FlushList(u32 type); // NghResFileInline.h
    static int s_nNumThumbnails; // 0x4927B8
    NghResNode **FindListByResType(u32 type);   // 0x2086C0
    // Puts a handle in its type's list under the ID, replacing the one there; an empty handle
    // takes the ID out of the list instead.
    virtual void Add(Memory::HandleNode *handle, int type, s16 id, const StringBuffer &name, bool a); // 0x207BE0
    // Wii: GetNghIndex, GetHouseIndex and GetUserIndex, inlined on PS2: a type's place in its
    // table, or -1.
    inline int GetNghIndex(u32 type);
    inline int GetHouseIndex(u32 type);
    inline int GetUserIndex(u32 type);
    // The resource types of each kind of list, by four-character code. Defined in the game's
    // data, not here: rebuild.py checks a function's own .rodata as a string, and these words
    // run into the next string without a NUL.
    static const u32 sNghTypes[4];   // 0x4B9D80: NGBH NBRS TATT FAMI
    static const u32 sHouseTypes[6]; // 0x4B9D90: SIMI HOUS Arry Objt ObjM DUMP
    static const u32 sUserTypes[2];  // 0x4B9DA8: User thmb
    virtual int Create(const StringBuffer &name);
    virtual void GetFileName(StringBuffer &name);
    virtual s16 Count(int type);
    virtual Memory::HandleNode *GetByID(int type, s16 id, void (*callback)(void *, int));
    virtual Memory::HandleNode *GetByName(int type, const StringBuffer &name, void (*callback)(void *, int)); // 0x252890
    virtual Memory::HandleNode *GetByIndex(int type, s16 index, void (*callback)(void *, int)); // 0x252898
    virtual void GetID(Memory::HandleNode *node, s16 *id);
    virtual int Delete(const StringBuffer &a);
    virtual int Open(const StringBuffer &a);
    virtual int CloseForReopen();
    virtual int Reopen();
    virtual int Close();
    virtual void Update();
    virtual int Writable();
    virtual int ValidFile();
    virtual s16 CountTypes();
    virtual int GetIndType(s16 a);
    virtual void GetName(Memory::HandleNode *a, StringBuffer &b);
    virtual int GetResType(Memory::HandleNode *a);
    virtual void GetIndex(Memory::HandleNode *a, s16 *b);
    virtual void FindUniqueName(int a, StringBuffer &b);
    virtual int FindUniqueID(int a);
    virtual void Detach(Memory::HandleNode *a);
    virtual void Load(Memory::HandleNode *a);
    virtual bool IsLittleEndian(Memory::HandleNode *a);
    virtual void SetID(Memory::HandleNode *a, s16 b);
    virtual void Write(Memory::HandleNode *a);
    virtual void Remove(Memory::HandleNode *a);
    virtual void SetInfo(Memory::HandleNode *a, s16 b, const StringBuffer &c, char d);

    // Wii: GetNumHouses, static; PS2 inlines it as a read of this word. Unsigned: the lot
    // list's index test is sltu (MMUTarget::GetLotListItemName). The variable's name is ours.
    static u32 sNumHouses; // 0x4927BC
    // Wii: s_nNumModifiableFamilies and GetNumModifiableFamilies, inlined as the one above.
    static int s_nNumModifiableFamilies; // 0x4927C0
    static int GetNumModifiableFamilies() { return s_nNumModifiableFamilies; }
    static u32 GetNumHouses() { return sNumHouses; }
    // Wii: s_nNumSimsPerFamily and GetNumSimsPerFamily, inlined the same way; unsigned, as
    // the divu in CAFTarget::EnterSimSelectorMode shows.
    static u32 s_nNumSimsPerFamily; // 0x4927C4
    static u32 GetNumSimsPerFamily() { return s_nNumSimsPerFamily; }
    int CopyDefaultNghToCache(const char *name); // 0x20CDD8  Wii's name
};

// Wii: NghSection, one kind of section in a save file: so many subsections of one size. A table
// of them ends with an empty one. Field names ours.
struct NghSection {
    u32 mCount;     // 0x00  Wii: GetSubSectionCnt
    u32 mSize;      // 0x04  Wii: GetSubSectionSize, of one subsection
    u32 mOffset;    // 0x08  Wii: GetSectionOffset
    u32 mTotalSize; // 0x0c  Wii: GetSectionTotalSize, the count times the size
    // Wii: the RegistryID whose functions read and write the section, 0 for none, and the first
    // subsection's SectionID (IsOffsetARegistrySubSection). Names ours.
    u32 mRegistryID; // 0x10
    u32 mSectionID;  // 0x14
};

// Wii: NghLayout, where each part of a save file goes.
class NghLayout {
public:
    u32 mVersion;          // 0x00  Wii: GetVersion
    NghSection *mSections; // 0x04  Wii: GetSection
    u32 mSectionCount;     // 0x08
    u32 mSubSectionCount;  // 0x0c
    u32 mTotalSize;        // 0x10  Wii: GetTotalSize
    u32 mSectionMaxSize;   // 0x14  Wii: GetSectionMaxSize
    // Init copies these four into NghResFile's statics. Wii has a getter for each.
    u32 mNumHouses;              // 0x18
    u32 mNumThumbnails;          // 0x1c
    u32 mNumModifiableFamilies;  // 0x20
    u32 mNumSimsPerFamily;       // 0x24

    u32 GetTotalSize() const { return mTotalSize; }
    NghSection &GetSection(u32 section) const { return mSections[section]; } // Wii's name
    u32 GetSubSectionCnt() const { return mSubSectionCount; }
    u32 GetSectionTotalSize(u32 section) const { return mSections[section].mTotalSize; }
    u32 GetSubSectionSize(u32 section) const { return mSections[section].mSize; } // Wii's name
    u32 GetSectionOffset(u32 section) const { return mSections[section].mOffset; } // Wii's name
    // Sections are counted from 0, and subsections through the whole file.
    int GetSectionNumberForOffset(u32 offset) const;    // 0x2531C8
    int GetSubSectionNumberForOffset(u32 offset) const; // 0x253200
    // Whether registered functions read and write the subsection at an offset, and which.
    bool IsOffsetARegistrySubSection(u32 offset, NghResFile::RegistryID &id, NghResFile::SectionID &section); // 0x20E868
};

// Wii: NghSubSectionIterator, all inline on PS2: walks a layout's subsections until the empty
// section at the end. Method names are the Wii's.
class NghSubSectionIterator {
public:
    NghLayout *mLayout; // 0x00
    u32 mSection;       // 0x04
    u32 mSubSection;    // 0x08
    u32 mOffset;        // 0x0c

    NghSubSectionIterator(NghLayout *layout)
    {
        mLayout = layout;
        mSection = 0;
        mSubSection = 0;
        mOffset = 0;
    }
    u32 GetCurrSection() const { return mSection; }
    u32 GetCurrSubSection() const { return mSubSection; }
    u32 GetCurrOffset() const { return mOffset; }
    u32 GetCurrSubSectionSize() { return mLayout->GetSubSectionSize(mSection); }
    void Next()
    {
        mOffset += GetCurrSubSectionSize();
        if (mSubSection < mLayout->GetSection(mSection).mCount - 1) {
            mSubSection++;
        } else if (mLayout->GetSection(mSection).mCount) {
            mSubSection = 0;
            mSection++;
        }
    }
};

#endif
