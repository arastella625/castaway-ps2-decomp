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

Memory::HandleNode *ChainResFile::GetByID(int type, s16 id, ResCallback callback)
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

// The lookups that can find something leave -98 when none did.
Memory::HandleNode *ChainResFile::GetByName(int type, const StringBuffer &name, ResCallback callback)
{
    SetError(0);
    Memory::HandleNode *result = 0;
    SetError(-98);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        result = mFiles[i].mFile->GetByName(type, name, callback);
        if (result)
            break;
        SetError(mFiles[i].mFile->GetError());
    }
    if (result)
        SetError(0);
    return result;
}

Memory::HandleNode *ChainResFile::GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback)
{
    SetError(0);
    Memory::HandleNode *result = 0;
    SetError(-98);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        result = mFiles[i].mFile->GetByIDAndLanguage(type, id, language, callback);
        if (result)
            break;
        SetError(mFiles[i].mFile->GetError());
    }
    if (result)
        SetError(0);
    return result;
}

// The changes go to the first writable member that takes them.
void ChainResFile::Write(Memory::HandleNode *node)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (mFiles[i].mFile->Writable()) {
            mFiles[i].mFile->Write(node);
            SetError(mFiles[i].mFile->GetError());
            if (!mFiles[i].mFile->GetError())
                return;
        }
    }
}

void ChainResFile::Remove(Memory::HandleNode *node)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (mFiles[i].mFile->Writable()) {
            mFiles[i].mFile->Remove(node);
            SetError(mFiles[i].mFile->GetError());
            if (!mFiles[i].mFile->GetError())
                return;
        }
    }
}

void ChainResFile::SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language)
{
    SetError(0);
    SetError(-99);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        if (mFiles[i].mFile->Writable()) {
            mFiles[i].mFile->SetInfo(node, id, name, language);
            SetError(mFiles[i].mFile->GetError());
            if (!mFiles[i].mFile->GetError())
                return;
        }
    }
}

// A writable member takes a type it lists, or, with mTypesExcluded, a type it does not list.
#ifdef NON_MATCHING
// 54 of 68 words line up (dr.ps1). The game walks the members with a pointer at each entry's
// start and keeps a second copy of it in s0, and loads mTypesExcluded before the inner loop;
// this keeps one pointer, at the vector (+4), with every field at -4/0/+0x10. Tried: indexing
// mFiles[i], a reference and a pointer to mFiles[i] in the body, the Wii's break form, end()
// read once, mpBegin/mpEnd directly (that one bases at +0 but loses the copy: 64 words).
int ChainResFile::TypeWritable(u32 type)
{
    ChainMemberFile *member = mFiles;
    for (int i = 0; i < 8 && member->mFile; i++, member++) {
        bool found = false;
        for (u32 *it = member->mTypes.begin(); it != member->mTypes.end(); it++) {
            if (*it == type)
                found = true;
        }
        if (found && !member->mTypesExcluded && member->mFile->Writable())
            return 1;
        if (!found && member->mTypesExcluded && member->mFile->Writable())
            return 1;
    }
    return 0;
}
#endif

// Wii: the index counts on through the members: each one's count is taken off until the index
// falls inside one.
Memory::HandleNode *ChainResFile::GetByIndex(int type, s16 index, ResCallback callback)
{
    SetError(0);
    Memory::HandleNode *result = 0;
    SetError(-98);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        s16 count = mFiles[i].mFile->Count(type);
        if (mFiles[i].mFile->GetError()) {
            SetError(mFiles[i].mFile->GetError());
            break;
        }
        if (index <= count) {
            result = mFiles[i].mFile->GetByIndex(type, index, callback);
            SetError(mFiles[i].mFile->GetError());
            break;
        }
        index -= count;
        if (index < 1)
            break;
    }
    if (result)
        SetError(0);
    return result;
}

// The types of every member, each once, in the order found. The Wii passes the vector a named
// allocator; on PS2 that constructor is empty, but the temporary keeps its 0x10 bytes of stack.
s16 ChainResFile::CountTypes()
{
    SetError(0);
    eastl::vector<int, eastl::allocator> types = eastl::vector<int, eastl::allocator>(eastl::allocator());
    BuildTypeVector(types);
    s16 count = types.size();
    return count;
}

// index counts from 1.
int ChainResFile::GetIndType(s16 index)
{
    SetError(0);
    eastl::vector<int, eastl::allocator> types = eastl::vector<int, eastl::allocator>(eastl::allocator());
    BuildTypeVector(types);
    if (index > 0 && (int)types.size() >= index)
        return types[index - 1];
    return 0;
}

// The members after the removed one move up a place, and the last place is cleared.
void ChainResFile::RemoveFile(const iResFile *file)
{
    bool found;
    do {
        found = false;
        for (int i = 0; i < 8; i++) {
            if (!found && mFiles[i].mFile == file) {
                mFiles[i].mFile = 0;
                found = true;
            }
            if (found) {
                if (i < 7)
                    mFiles[i] = mFiles[i + 1];
                else
                    mFiles[i].mFile = 0;
            }
        }
    } while (found);
}

// The members' type vectors are freed, last first; iResFile's destructor does the rest.
ChainResFile::~ChainResFile()
{
}

// Wii: BuildTypeVector. Each member's types, asked for from the last index down, are added once.
void ChainResFile::BuildTypeVector(eastl::vector<int, eastl::allocator> &types)
{
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        s16 count = mFiles[i].mFile->CountTypes();
        if (mFiles[i].mFile->GetError()) {
            SetError(mFiles[i].mFile->GetError());
            count = 0;
        }
        while (count) {
            int type = mFiles[i].mFile->GetIndType(count);
            bool found = false;
            for (int *it = types.begin(); it != types.end(); it++) {
                if (*it == type) {
                    found = true;
                    break;
                }
            }
            if (!found)
                types.push_back(type);
            count--;
        }
    }
}

// Wii: AddWithLanguage. A resource already there under the ID and language is removed first
// (detached and looked up again when it is the one being added). The first writable member
// that takes the type gets it; -92 says a member refused the type, -94 that none took it.
void ChainResFile::AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, char language, bool a)
{
    SetError(0);
    Memory::HandleNode *existing = (Memory::HandleNode *)GetByIDAndLanguage(type, id, language, 0);
    if (existing) {
        if (existing == node) {
            Detach(existing);
            existing = (Memory::HandleNode *)GetByIDAndLanguage(type, id, language, 0);
        }
        Remove(existing);
        if (GetError())
            return;
    }
    SetError(-94);
    for (int i = 0; i < 8 && mFiles[i].mFile; i++) {
        bool takes = true;
        bool found = false;
        for (u32 *it = mFiles[i].mTypes.begin(); it != mFiles[i].mTypes.end(); it++) {
            if (*it == type) {
                found = true;
                break;
            }
        }
        if (mFiles[i].mTypesExcluded) {
            if (found)
                takes = false;
        } else {
            if (!found)
                takes = false;
        }
        if (!takes) {
            SetError(-92);
            continue;
        }
        if (mFiles[i].mFile->Writable()) {
            mFiles[i].mFile->AddWithLanguage(node, type, id, name, language, a);
            SetError(mFiles[i].mFile->GetError());
            return;
        }
    }
}

void ChainResFile::AddProhibitedType(const iResFile *file, u32 type)
{
    for (int i = 0; i < 8; i++) {
        if (mFiles[i].mFile == file) {
            if (mFiles[i].mTypes.size() == 0 || mFiles[i].mTypesExcluded) {
                mFiles[i].mTypesExcluded = true;
                mFiles[i].mTypes.push_back(type);
            }
            return;
        }
    }
}

void ChainResFile::AddExclusiveType(const iResFile *file, u32 type)
{
    for (int i = 0; i < 8; i++) {
        if (mFiles[i].mFile == file) {
            if (mFiles[i].mTypes.size() == 0 || !mFiles[i].mTypesExcluded) {
                mFiles[i].mTypesExcluded = false;
                mFiles[i].mTypes.push_back(type);
            }
            return;
        }
    }
}

// Wii's name. The first free place takes the file, with no types of its own.
void ChainResFile::AddFile(iResFile *file)
{
    for (int i = 0; i < 8; i++) {
        if (mFiles[i].mFile == 0) {
            mFiles[i].mFile = file;
            mFiles[i].mTypesExcluded = true;
            mFiles[i].mTypes.erase(mFiles[i].mTypes.begin(), mFiles[i].mTypes.end());
            break;
        }
    }
}
