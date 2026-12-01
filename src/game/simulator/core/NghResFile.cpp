#include "game/simulator/core/NghResFile.h"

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

int NghResFile::CountTypes()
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
void *NghResFile::GetByID(int type, s16 id, void (*callback)(void *, int))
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
void *NghResFile::GetByName(int type, const StringBuffer &name, void (*callback)(void *, int))
{
    return 0;
}

// Wii: GetByIndex. The index counts from 1; the node found becomes the current one.
void *NghResFile::GetByIndex(int type, s16 index, void (*callback)(void *, int))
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
