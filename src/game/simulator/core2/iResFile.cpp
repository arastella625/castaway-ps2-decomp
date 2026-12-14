#include "game/simulator/core2/iResFile.h"
#include "game/simulator/utility/StackString.h"
#include "game/simulator/core2/HandleNode.h"

iResFile::iResFile()
{
    field_0x8 = 0;
    Link();
    SetError(0);
}

iResFile::~iResFile()
{
    Unlink();
}

s32 iResFile::GetError()
{
    return field_0x4;
}

void iResFile::SetError(int value)
{
    field_0x4 = value;
}

iResFile *iResFile::_dyncastimpl(SCID id)
{
    if (id == 0x10)
        return this;
    return 0;
}

// The language is not used: the resource's ID is read and 0 returned.
char iResFile::GetLanguage(Memory::HandleNode *node)
{
    s16 id;
    GetID(node, &id);
    return 0;
}

// Only language 0 is supported; any other sets error -91.
Memory::HandleNode *iResFile::GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback)
{
    if (language != 0) {
        field_0x4 = -91; // SetError, inlined here
        return 0;
    }
    return GetByID(type, id, callback);
}

// BUG: the name is dropped: Add gets an empty string, and the language is not stored.
void iResFile::AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name,
                               char language, bool a)
{
    StackString<64> empty;
    Add(node, type, id, empty, a);
}

void iResFile::Release(Memory::HandleNode *node)
{
    Detach(node);
    if (field_0x4 == 0) // GetError, inlined here
        Memory::HFree(node);
}

// Delete answers -40 when there is no file to delete.
int iResFile::Open(const StringBuffer &name, OpenFlags flags)
{
    int result;
    if (flags & 2) {
        result = Delete(name);
        if (result != -40)
            return result;
        result = Create(name);
        if (result != 0)
            return result;
    }
    result = Open(name);
    if (result != 0 && (flags & 1)) {
        result = Create(name);
        if (result == 0)
            result = Open(name);
    }
    return result;
}
