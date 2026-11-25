#include "game/simulator/core2/PropTableImpl.h"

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
