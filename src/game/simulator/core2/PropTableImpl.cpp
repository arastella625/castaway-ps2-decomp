#include "game/simulator/core2/PropTableImpl.h"

PropTable *PropTable::CreateInstance()
{
    return new PropTableImpl;
}

void PropTable::DestroyInstance(PropTable *table)
{
    delete table;
}

PropTableImpl::PropTableImpl()
{
    field_0x4 = 0;
}
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

s16 PropTableImpl::GetID()
{
    return field_0x4->field_0x4;
}

int PropTableImpl::GetEntryName(int a)
{
    return 0;
}

int PropTableImpl::CountEntries() const
{
    return field_0x4->mEntries.size();
}

PropRef *PropTableImpl::GetEntry(int i)
{
    if (i < field_0x4->mEntries.size())
        return field_0x4->mEntries[i];
    return 0;
}

PropTableImpl::~PropTableImpl()
{
}

// 0 when the namespace's file has the table, else -1.
int PropTableImpl::Load(u32 file, s16 id)
{
    ResFileData *data = GetObjectFolder()->GetFileByID(file)->GetResFileData();
    const PropRefTable *found = FindRes<const PropRefTable>(data->mPropTables.begin(), data->mPropTables.end(), id);
    if (found) {
        field_0x4 = found;
        return 0;
    }
    return -1;
}
