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

void TreeTableAdScratch::AddRef()
{
    field_0xc++;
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
