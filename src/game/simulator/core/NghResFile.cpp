#include "game/simulator/core/NghResFile.h"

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
