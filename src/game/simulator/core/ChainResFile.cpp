#include "game/simulator/core/ChainResFile.h"
#include "game/simulator/utility/StringBuffer.h"

// Every loop walks the member files in order and stops at the first empty one.

// BUG: anything but its own ID goes back through the vtable's slot 1, which is this function
// again, on both builds.
iResFile *ChainResFile::_dyncastimpl(SCID id)
{
    if (id == 0xF)
        return this;
    return _dyncastimpl(id);
}

s16 ChainResFile::CountFiles()
{
    int count = 0;
    for (int i = 0; i < 8 && mFiles[i].mFile; i++)
        count++;
    return count;
}

iResFile *ChainResFile::GetFile(s16 index)
{
    int count = 0;
    iResFile *file = 0;
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (count == index) {
            file = mFiles[i].mFile;
            break;
        }
        count++;
    }
    return file;
}

// The last member's non-zero result is the chain's.
int ChainResFile::Close()
{
    int result = 0;
    SetError(0);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        int r = mFiles[i].mFile->Close();
        if (r)
            result = r;
    }
    return result;
}

int ChainResFile::CloseForReopen()
{
    int result = 0;
    SetError(0);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        int r = mFiles[i].mFile->CloseForReopen();
        if (r)
            result = r;
    }
    return result;
}

int ChainResFile::Reopen()
{
    int result = 0;
    SetError(0);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        int r = mFiles[i].mFile->Reopen();
        if (r)
            result = r;
    }
    return result;
}

// Only writable members are updated; the first error is kept.
void ChainResFile::Update()
{
    int error = 0;
    SetError(0);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (mFiles[i].mFile->Writable()) {
            mFiles[i].mFile->Update();
            int e = mFiles[i].mFile->GetError();
            if (e && !error)
                error = e;
        }
    }
    SetError(error);
}

int ChainResFile::Writable()
{
    SetError(0);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (mFiles[i].mFile->Writable())
            return 1;
    }
    return 0;
}

int ChainResFile::ValidFile()
{
    SetError(0);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (mFiles[i].mFile->ValidFile())
            return 1;
    }
    return 0;
}

s16 ChainResFile::Count(int type)
{
    SetError(0);
    int count = 0;
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        count += mFiles[i].mFile->Count(type);
        if (mFiles[i].mFile->GetError()) {
            SetError(mFiles[i].mFile->GetError());
            return 0;
        }
    }
    return count;
}

void *ChainResFile::GetByID(int type, s16 id, void (*callback)(void *, int))
{
    return GetByIDAndLanguage(type, id, 0, callback);
}

void ChainResFile::GetName(Memory::HandleNode *node, StringBuffer &name)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        mFiles[i].mFile->GetName(node, name);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            return;
    }
}

int ChainResFile::GetResType(Memory::HandleNode *node)
{
    SetError(0);
    int type = 0;
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        type = mFiles[i].mFile->GetResType(node);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            break;
    }
    return type;
}

void ChainResFile::GetID(Memory::HandleNode *node, s16 *id)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        mFiles[i].mFile->GetID(node, id);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            return;
    }
}

void ChainResFile::GetIndex(Memory::HandleNode *node, s16 *index)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        mFiles[i].mFile->GetIndex(node, index);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            return;
    }
}

char ChainResFile::GetLanguage(Memory::HandleNode *node)
{
    SetError(0);
    SetError(-99);
    char language = 0;
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        language = mFiles[i].mFile->GetLanguage(node);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            break;
    }
    return language;
}

bool ChainResFile::IsLittleEndian(Memory::HandleNode *node)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        bool little = mFiles[i].mFile->IsLittleEndian(node);
        if (!mFiles[i].mFile->GetError()) {
            SetError(0);
            return little;
        }
    }
    return false;
}

// Every member is asked in turn, each starting from the name the last one left.
void ChainResFile::FindUniqueName(int type, StringBuffer &name)
{
    SetError(0);
    if (!name.length())
        name.append("anonymous 0", -1);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++)
        mFiles[i].mFile->FindUniqueName(type, name);
}

// Only the first member is asked.
int ChainResFile::FindUniqueID(int type)
{
    SetError(0);
    if (!mFiles[0].mFile)
        return 0;
    return mFiles[0].mFile->FindUniqueID(type);
}

void ChainResFile::Detach(Memory::HandleNode *node)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        mFiles[i].mFile->Detach(node);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            return;
    }
}

void ChainResFile::Load(Memory::HandleNode *node)
{
    SetError(-95);
}

void ChainResFile::SetID(Memory::HandleNode *node, s16 id)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        mFiles[i].mFile->SetID(node, id);
        SetError(mFiles[i].mFile->GetError());
        if (!mFiles[i].mFile->GetError())
            return;
    }
}

void ChainResFile::Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a)
{
    AddWithLanguage(node, type, id, name, 0, a);
}
