#include "game/simulator/core2/QuickResFile.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "common/ERQuickdata.h"

QuickResFile::QuickResFile()
{
}

QuickResFile::~QuickResFile()
{
    GetObjectFolder()->DeletingResFile(this);
}

// BUG: the same fallback as SeqResFile's, a virtual call that lands here again.
iResFile *QuickResFile::_dyncastimpl(SCID id)
{
    if (id == 0x11)
        return this;
    return ((iResFile *)this)->_dyncastimpl(id);
}

int QuickResFile::Create(const StringBuffer &name)
{
    return -95;
}

int QuickResFile::Delete(const StringBuffer &name)
{
    return -95;
}

int QuickResFile::Open(const StringBuffer &name)
{
    GetObjectFolder()->CreatingResFile(this);
    return 0;
}

int QuickResFile::CloseForReopen()
{
    return 0;
}

int QuickResFile::Reopen()
{
    return 0;
}

int QuickResFile::Close()
{
    return 0;
}

void QuickResFile::Update()
{
}

int QuickResFile::Writable()
{
    return 0;
}

// The file's row name in the objects database (Wii: ERQuickdata::GetRowName<ResFile>, inlined).
void QuickResFile::GetFileName(StringBuffer &name)
{
    name.erase();
    if (field_0x8 == 0)
        return;
    ERQuickdata *database = GetObjectFolder()->mDatabase;
    if (database == 0)
        return;
    u32 index;
    const ERQTable *table = database->findRow(field_0x8, &index);
    const char *rowName = 0;
    if (table && table->field_0x8)
        rowName = ((const char **)table->field_0x8)[index];
    if (rowName)
        name.copy(rowName);
}

int QuickResFile::ValidFile()
{
    return field_0x8 != 0;
}

s16 QuickResFile::CountTypes()
{
    return 0;
}

int QuickResFile::GetIndType(s16 index)
{
    return 0;
}

s16 QuickResFile::Count(int type)
{
    return 0;
}

Memory::HandleNode *QuickResFile::GetByID(int type, s16 id, ResCallback callback)
{
    return 0;
}

Memory::HandleNode *QuickResFile::GetByName(int type, const StringBuffer &name, ResCallback callback)
{
    return 0;
}

Memory::HandleNode *QuickResFile::GetByIndex(int type, s16 index, ResCallback callback)
{
    return 0;
}

Memory::HandleNode *QuickResFile::GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback)
{
    return 0;
}

void QuickResFile::GetName(Memory::HandleNode *node, StringBuffer &name)
{
    name.erase();
}

int QuickResFile::GetResType(Memory::HandleNode *node)
{
    return 0;
}

void QuickResFile::GetID(Memory::HandleNode *node, s16 *id)
{
    *id = 0;
}

void QuickResFile::GetIndex(Memory::HandleNode *node, s16 *index)
{
    *index = 0;
}

char QuickResFile::GetLanguage(Memory::HandleNode *node)
{
    return 0;
}

void QuickResFile::FindUniqueName(int type, StringBuffer &name)
{
    name.erase();
}

int QuickResFile::FindUniqueID(int type)
{
    return 0;
}

void QuickResFile::Detach(Memory::HandleNode *node)
{
}

void QuickResFile::Load(Memory::HandleNode *node)
{
}

bool QuickResFile::IsLittleEndian(Memory::HandleNode *node)
{
    return true;
}

void QuickResFile::SetID(Memory::HandleNode *node, s16 id)
{
}

void QuickResFile::Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a)
{
}

void QuickResFile::AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name,
                                   char language, bool a)
{
}

void QuickResFile::Write(Memory::HandleNode *node)
{
}

void QuickResFile::Remove(Memory::HandleNode *node)
{
}

void QuickResFile::SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language)
{
}

void QuickResFile::GetString(StringBuffer &out, s16 id, s16 index)
{
    out.erase();
    ResFileData *data = field_0x8;
    if (data == 0)
        return;
    const AStringSet *begin = data->mStringSets.begin();
    const AStringSet *set = FindRes(begin, (const AStringSet *)data->mStringSets.end(), id);
    if (set == 0)
        return;
    if (index < 1 || set->mStrings.size() < index)
        return;
    const char *text = set->mStrings[index - 1];
    if (text)
        out.append(text, -1);
}
