#include "game/simulator/objectdata/TreeTableAdQuickData.h"

s16 TreeTableAdQuickData::GetPersonalityAd() const
{
    return field_0x4->field_0x0;
}

s16 TreeTableAdQuickData::GetMin() const
{
    return field_0x4->field_0x2;
}

s16 TreeTableAdQuickData::GetRange() const
{
    return field_0x4->field_0x4;
}

void TreeTableAdQuickData::SetPersonalityAd(int a)
{
}

void TreeTableAdQuickData::SetMin(int a)
{
}

void TreeTableAdQuickData::SetMax(int a)
{
}

void TreeTableAdQuickData::SetRange(int a)
{
}

int TreeTableAdQuickData::AddRef()
{
    return ++field_0x8;
}

int TreeTableAdQuickData::GetMax() const
{
    return field_0x4->GetMax();
}

ITreeTableAd &TreeTableAdQuickData::operator=(const ITreeTableAd &other)
{
    return *this;
}

int TreeTableAdQuickData::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x6bf32227:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int TreeTableAdQuickData::Release()
{
    if (--field_0x8 != 0)
        return field_0x8;
    delete this;
    return 0;
}

TreeTableAdQuickData::~TreeTableAdQuickData()
{
    field_0x4 = 0;
}
