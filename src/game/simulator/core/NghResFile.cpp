#include "engine/core/EApp.h"
#include "game/simulator/core/NghResFile.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "common/EGlobal.h"
#include "engine/manager/EControllerManager.h"
#include "base/core/EFile.h"
#include "base/core/EFileSystem.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/resource/EResourceLoader.h"

inline int NghResFile::GetNghIndex(u32 type)
{
    for (int i = 0; i < 4; i++) {
        if (type == sNghTypes[i])
            return i;
    }
    return -1;
}

inline int NghResFile::GetHouseIndex(u32 type)
{
    for (int i = 0; i < 6; i++) {
        if (type == sHouseTypes[i])
            return i;
    }
    return -1;
}

inline int NghResFile::GetUserIndex(u32 type)
{
    for (int i = 0; i < 2; i++) {
        if (type == sUserTypes[i])
            return i;
    }
    return -1;
}

void NghResFile::Add(Memory::HandleNode *handle, int type, s16 id, const StringBuffer &name, bool a)
{
    NghResNode **list = FindListByResType(type);
    NghResNode *prev = 0;
    NghResNode *node;
    for (node = *list; node; node = node->mNext) {
        if (node->mID == id)
            break;
        prev = node;
    }
    if (!node) {
        if (Memory::HGetSize(handle)) {
            if (prev) {
                node = new NghResNode;
                prev->mNext = node;
            } else {
                node = new NghResNode;
                *list = node;
            }
            node->mID = id;
            node->mData = handle;
        } else {
            Memory::HFree(handle);
        }
    } else if (!Memory::HGetSize(handle)) {
        Memory::HFree(handle);
        if (prev)
            prev->mNext = node->mNext;
        else
            *list = node->mNext;
        delete node;
    } else {
        Memory::HFree(node->mData);
        node->mData = handle;
    }
}

NghResFile::~NghResFile()
{
    reset();
    delete[] mNghLists;
    delete[] mUserLists;
    for (u32 i = 0; i < sNumHouses; i++)
        delete[] mHouseLists[i];
    delete[] mHouseLists;
    delete[] mThumbnails;
    delete mCache;
    mCache = 0;
}

inline void NghResFile::DeleteList(NghResNode *node)
{
    NghResNode *cur;
    while ((cur = node) != 0) {
        node = node->mNext;
        delete cur;
    }
}

// Empties every resource list and the thumbnails, and goes back to house 0.
void NghResFile::reset()
{
    int i;
    for (i = 0; i < 4; i++) {
        DeleteList(mNghLists[i]);
        mNghLists[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        DeleteList(mUserLists[i]);
        mUserLists[i] = 0;
    }
    for (i = 0; i < (int)sNumHouses; i++) {
        for (int j = 0; j < 6; j++) {
            DeleteList(mHouseLists[i][j]);
            mHouseLists[i][j] = 0;
        }
    }
    for (i = 0; i < s_nNumThumbnails; i++)
        mThumbnails[i] = 0;
    mHouse = 0;
}

// The list head for a resource type, or none for a type in no table.
NghResNode **NghResFile::FindListByResType(u32 type)
{
    NghResNode **list = 0;
    int index = GetNghIndex(type);
    if (index >= 0) {
        list = &mNghLists[index];
    } else {
        index = GetHouseIndex(type);
        if (index >= 0) {
            list = &mHouseLists[mHouse][index];
        } else {
            index = GetUserIndex(type);
            if (index >= 0)
                list = &mUserLists[index];
        }
    }
    return list;
}

int NghResFile::Delete(const StringBuffer &a)
{
    return 0;
}

int NghResFile::Open(const StringBuffer &a)
{
    return 0;
}

int NghResFile::CloseForReopen()
{
    return 0;
}

int NghResFile::Reopen()
{
    return 0;
}

int NghResFile::Close()
{
    return 0;
}

void NghResFile::Update()
{
}

int NghResFile::Writable()
{
    return 0;
}

int NghResFile::ValidFile()
{
    return 1;
}

s16 NghResFile::CountTypes()
{
    return 0;
}

int NghResFile::GetIndType(s16 a)
{
    return 0;
}

void NghResFile::GetName(Memory::HandleNode *a, StringBuffer &b)
{
}

int NghResFile::GetResType(Memory::HandleNode *a)
{
    return 0;
}

void NghResFile::GetIndex(Memory::HandleNode *a, s16 *b)
{
}

void NghResFile::FindUniqueName(int a, StringBuffer &b)
{
}

int NghResFile::FindUniqueID(int a)
{
    return 0;
}

void NghResFile::Detach(Memory::HandleNode *a)
{
}

void NghResFile::Load(Memory::HandleNode *a)
{
}

bool NghResFile::IsLittleEndian(Memory::HandleNode *a)
{
    return true;
}

void NghResFile::SetID(Memory::HandleNode *a, s16 b)
{
}

void NghResFile::Write(Memory::HandleNode *a)
{
}

void NghResFile::Remove(Memory::HandleNode *a)
{
}

void NghResFile::SetInfo(Memory::HandleNode *a, s16 b, const StringBuffer &c, char d)
{
}

// Wii: Create, which only resets the file.
int NghResFile::Create(const StringBuffer &name)
{
    reset();
    return 0;
}

void NghResFile::GetFileName(StringBuffer &name)
{
    name.copy(mFileName);
}

s16 NghResFile::Count(int type)
{
    NghResNode *node = *FindListByResType(type);
    int count = 0;
    while (node) {
        node = node->mNext;
        count++;
    }
    return count;
}

// Wii: GetByID. The callback isn't called.
Memory::HandleNode *NghResFile::GetByID(int type, s16 id, void (*callback)(void *, int))
{
    for (NghResNode *node = *FindListByResType(type); node != 0; node = node->mNext) {
        if (node->mID == id)
            return node->mData;
    }
    return 0;
}

void NghResFile::GetID(Memory::HandleNode *node, s16 *id)
{
    *id = mCurrent->mID;
}

// Wii: GetByName. A neighbourhood file has no names.
Memory::HandleNode *NghResFile::GetByName(int type, const StringBuffer &name, void (*callback)(void *, int))
{
    return 0;
}

// Wii: GetByIndex. The index counts from 1; the node found becomes the current one.
Memory::HandleNode *NghResFile::GetByIndex(int type, s16 index, void (*callback)(void *, int))
{
    NghResNode *node = *FindListByResType(type);
    for (s16 i = 1; node; i++) {
        if (i == index) {
            mCurrent = node;
            return node->mData;
        }
        node = node->mNext;
    }
    return 0;
}

NghResFile::NghResFile() : field_0x10(1), mFileName(mFileNameBuffer, sizeof(mFileNameBuffer)), mRegistry(eastl::allocator())
{
    mStoreChecksum = true;
    mHouse = 0;
    mNghLists = 0;
    mHouseLists = 0;
    mUserLists = 0;
    mCurrent = 0;
    mCache = 0;
    mThumbnails = 0;
    mLayout = 0;
    field_0x154 = false;
    mCache = new MemoryCardCache;
    mLayout = &s_nghLayout11;
    Init();
}

void NghResFile::SetCurrentHouse(u32 house)
{
    mHouse = house - 1;
}

void NghResFile::FlushHouseData(u32 house) const
{
    for (int i = 0; i < 6; i++) {
        DeleteList(mHouseLists[house - 1][i]);
        mHouseLists[house - 1][i] = 0;
    }
}

void NghResFile::FlushCharacterData(bool all)
{
    for (int i = 0; i < 2; i++) {
        if (all || i != 1) {
            DeleteList(mUserLists[i]);
            mUserLists[i] = 0;
        }
    }
    if (all) {
        for (u32 i = 0; i < (u32)s_nNumThumbnails; i++)
            mThumbnails[i] = 0;
    }
}

void NghResFile::FlushNeighborData()
{
    for (int i = 0; i < 4; i++) {
        DeleteList(mNghLists[i]);
        mNghLists[i] = 0;
    }
}

u16 NghResFile::GetResIDFromThumbGUID(u32 guid) const
{
    for (u32 i = 0; i < (u32)s_nNumThumbnails; i++) {
        if (mThumbnails[i] == guid)
            return i + 1;
    }
    return 0;
}

inline void NghResFile::FlushAllHouseContentsInline()
{
    for (u32 i = 0; i < sNumHouses; i++)
        FlushHouseContents(i + 1);
}

void NghResFile::FlushAllHouseContents()
{
    FlushAllHouseContentsInline();
}

// Wii: LoadFromMemoryCardCache. The host, both and thumbnail sections are read in turn, each
// flushed first, and the first that doesn't return 1 ends it; after all three the house
// contents are flushed too. The controllers are flushed at the end either way.
int NghResFile::LoadFromMemoryCardCache()
{
    Globs::pEORGlobals->BeginSaveGame();
    mFileName.copy(s_saveFileName);
    int result;
    // The game's blocks are a loop's: the house flushing comes first and is jumped over.
    do {
        field_0x10 = 0;
        FlushSection(0);
        result = ReadHostSection(0, false);
        if (result != 1)
            break;
        FlushSection(1);
        result = ReadBothSection(0, false);
        if (result != 1)
            break;
        FlushSection(2);
        result = ReadThumbSection(0, false);
        if (result != 1)
            break;
        FlushAllHouseContentsInline();
        field_0x10 = 0;
    } while (0);
    Globs::pEORGlobals->EndSaveGame();
    _pCtrlMan->Flush();
    return result;
}

// The test is the third list, the Arry resources.
bool NghResFile::AreHouseContentsLoaded(u32 house) const
{
    return AreHouseContentsLoadedInline(house);
}

inline EMC_OpStatus MemoryCardCache::GetSection(const NghLayout *layout, char *buffer, u32 offset, u32 size)
{
    if (!field_0x14) {
        mError = 1;
        return kEMC_Failed;
    }
    int index = layout->GetSubSectionNumberForOffset(offset);
    if (mSubsections) {
        NghResFileSectionHeader *header = (NghResFileSectionHeader *)mSubsections[index];
        if (header) {
            u32 count = size;
            if (offset != 0 && offset != layout->GetSectionOffset(1) && size > header->GetSize()) {
                count = header->GetSize();
                memset(buffer, 0, size);
            }
            memcpy(buffer, mSubsections[index], count);
            return kEMC_Ok;
        }
    }
    mError = 3;
    return kEMC_Failed;
}

// Wii: ReadSection. The block is freed again unless the read worked.
char *NghResFile::ReadSection(u32 offset, u32 size, bool &cached, EMC_OpStatus &status)
{
    char *buffer = (char *)MainHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
    status = kEMC_Failed;
    if (field_0x10 == 1) {
        EFile *file = 0;
        _eorFileSys.Create(file, mFileName.c_str(), "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
        if (!file) {
            MainHeap()->Free(buffer);
            status = kEMC_Failed;
            return 0;
        }
        if (_pResLoader->ReadData(file, buffer, offset, size, true, 0) == size)
            status = kEMC_Ok;
        _eorFileSys.Destroy(file);
        cached = false;
    } else {
        status = GetMemoryCardCache()->GetSection(mLayout, buffer, offset, size);
        cached = true;
    }
    if (status != kEMC_Ok) {
        MainHeap()->Free(buffer);
        buffer = 0;
    }
    return buffer;
}

inline int NghResFile::WriteThumbSectionInline(void *buffer)
{
    int result = 0;
    u32 size = mLayout->GetSubSectionSize(4);
    s16 count = s_nNumThumbnails;
    for (int i = 0; i < count; i++) {
        void *at = 0;
        if (buffer)
            at = (u8 *)buffer + i * size;
        u32 a = 0;
        u32 b = 0;
        result = WriteThumbSubSection(at, i, a, b);
        if (result != 1)
            break;
    }
    return result;
}

// Not matched: 17 of 118 words differ (aligned), all register choice. GCC keeps the address of
// Globs::pEORGlobals in fp from BeginSaveGame to EndSaveGame, where the game loads it afresh and
// spends the register on the constant 1 that both loops compare with (s4, s5), so the house
// loop's registers rotate. Tried: the house loop as a while, the result tested in the
// assignment, a named constant, i set to the house; mHouse and the name copy inside the do,
// which the game's block order needs, fixed the size and the order. A named constant for just
// one of the loops, or for every comparison, is further off, and the permuter found nothing.
#ifdef NON_MATCHING
// Wii: SaveToMemoryCardCache. The host, both and thumbnail sections are written in turn, then
// every house whose contents are loaded; the first that doesn't return 1 ends it, and the file
// name goes back to what it was. Houses other than the current one are flushed once written.
int NghResFile::SaveToMemoryCardCache()
{
    Globs::pEORGlobals->BeginSaveGame();
    StackString<260> name(mFileName);
    int result;
    do {
        u32 current = GetCurrentHouse();
        mFileName.copy(s_saveFileName);
        result = WriteHostSection(0);
        if (result != 1)
            break;
        result = WriteBothSection(0);
        if (result != 1)
            break;
        result = WriteThumbSectionInline(0);
        if (result != 1)
            break;
        u32 i;
        for (i = 0; i < GetNumHouses(); i++) {
            u32 house = i + 1;
            if (AreHouseContentsLoadedInline(house)) {
                result = SaveHouseContents(house, 0);
                if (result != 1)
                    break;
                if (house != current)
                    FlushHouseContents(house);
            }
        }
        if (i == GetNumHouses())
            field_0x10 = 0;
    } while (0);
    Globs::pEORGlobals->EndSaveGame();
    if (result != 1)
        mFileName.copy(name);
    return result;
}
#endif

void NghResFile::GetDefaultNghPath(const char *name, StackString<260> &path) const
{
    path.copy(StackString<260>(_pApp->GetRootDirectory()));
    path.append(name, -1);
}

bool NghResFile::RegisterSection(RegistryID id, SaveFn save, LoadFn load, LoadFn saveComplete)
{
    for (RegistryNode *node = mRegistry.begin(); node < mRegistry.end(); ++node) {
        if (node->mID == id)
            return false;
    }
    mRegistry.push_back(RegistryNode(id, save, load, saveComplete));
    return true;
}

inline bool NghResFile::FindNodeInRegistry(RegistryID id, RegistryNode &node)
{
    bool found = false;
    for (RegistryNode *i = mRegistry.begin(); i < mRegistry.end(); ++i) {
        if (i->mID == id) {
            node = *i;
            found = true;
            break;
        }
    }
    return found;
}

void NghResFile::SectionSaveViaRegistry(RegistryID id, SectionID section, SaveRecord &record)
{
    RegistryNode node;
    if (FindNodeInRegistry(id, node) && node.mSave)
        node.mSave(section, record);
}

void NghResFile::SaveCompleteViaRegistry(RegistryID id, SectionID section, SaveRecord &record)
{
    RegistryNode node;
    if (FindNodeInRegistry(id, node) && node.mSaveComplete)
        node.mSaveComplete(section, record);
}

void NghResFile::SectionLoadViaRegistry(RegistryID id, SectionID section, SaveRecord &record)
{
    RegistryNode node;
    if (FindNodeInRegistry(id, node) && node.mLoad)
        node.mLoad(section, record);
}

void NghResFile::SetStoreChecksum(bool store)
{
    mStoreChecksum = store;
}

void NghResFile::ResetChecksums()
{
    m_uBothSectionChecksum = 0;
    m_uLastBothSectionChecksum = 0;
}

int NghLayout::GetSectionNumberForOffset(u32 offset) const
{
    int left = offset;
    int number = 0;
    for (const NghSection *section = mSections; section->mSize; section++) {
        left -= section->mTotalSize;
        if (left < 0)
            break;
        number++;
    }
    return number;
}

int NghLayout::GetSubSectionNumberForOffset(u32 offset) const
{
    int left = offset;
    int number = 0;
    for (int section = 0; mSections[section].mSize; section++) {
        for (u32 i = 0; i < mSections[section].mCount; i++) {
            left -= mSections[section].mSize;
            if (left < 0)
                break;
            number++;
        }
        if (left < 0)
            break;
    }
    return number;
}

// Arry, Objt, ObjM and DUMP go; SIMI and HOUS stay loaded.
void NghResFile::FlushHouseContents(u32 house) const
{
    DeleteList(mHouseLists[house - 1][2]);
    mHouseLists[house - 1][2] = 0;
    DeleteList(mHouseLists[house - 1][3]);
    mHouseLists[house - 1][3] = 0;
    DeleteList(mHouseLists[house - 1][4]);
    mHouseLists[house - 1][4] = 0;
    DeleteList(mHouseLists[house - 1][5]);
    mHouseLists[house - 1][5] = 0;
}

inline int MemoryCardCache::Init(NghLayout *layout)
{
    if (mInitialized)
        return 1;
    field_0x14 = false;
    mHasConfig = false;
    mLayout = layout;
    DestroySubsectionCache();
    int size = layout->GetSubSectionCnt() * sizeof(void *);
    mSubsections = (void **)MainHeap()->MallocAlignedWrapper(size, 4, 0, 0);
    memset(mSubsections, 0, size);
    mSubsectionSizes = (u32 *)MainHeap()->MallocWrapper(layout->GetSubSectionCnt() * sizeof(u32), 0);
    memset(mSubsectionSizes, 0, layout->GetSubSectionCnt() * sizeof(u32));
    if (!mBuffer) {
        mBuffer = ResourceHeap()->MallocAlignedWrapper(0x2000, 0x40, 0, 0);
        if (!mBuffer) {
            mError = 2;
            return 0;
        }
    }
    mInitialized = true;
    mError = 0;
    return 1;
}

MemoryCardCache *NghResFile::GetMemoryCardCache()
{
    if (!mCache->mInitialized)
        mCache->Init(mLayout);
    return mCache;
}
