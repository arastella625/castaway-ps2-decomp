#include "game/simulator/core2/TreeTableAdScratch.h"

s16 TreeTableAdScratch::GetPersonalityAd() const
{
    return field_0x4;
}

s16 TreeTableAdScratch::GetMin() const
{
    return field_0x6;
}

s16 TreeTableAdScratch::GetRange() const
{
    return field_0x8;
}

int TreeTableAdScratch::AddRef()
{
    return ++field_0xc;
}

void TreeTableAdScratch::SetPersonalityAd(int value)
{
    field_0x4 = value;
}

void TreeTableAdScratch::SetMin(int value)
{
    field_0x6 = value;
}

int TreeTableAdScratch::GetMax() const
{
    return field_0x6 + field_0x8;
}

void TreeTableAdScratch::SetMax(int value)
{
    field_0x8 = value - field_0x6;
}

void TreeTableAdScratch::SetRange(int value)
{
    field_0x8 = value;
}

int TreeTableAdScratch::QueryInterface(u32 id, void **out)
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

int TreeTableAdScratch::Release()
{
    if (--field_0xc != 0)
        return field_0xc;
    delete this;
    return 0;
}

// Copied through the other ad's getters: the personality variable, the min and the range.
ITreeTableAd &TreeTableAdScratch::operator=(const ITreeTableAd &other)
{
    SetPersonalityAd(other.GetPersonalityAd());
    SetMin(other.GetMin());
    SetRange(other.GetRange());
    return *this;
}

TreeTableAdScratch::~TreeTableAdScratch()
{
}
