#include "base/core/EDataHeader.h"
#include "game/simulator/core2/TreeStack.h"

EDataHeader::EDataHeader()
{
    mName = 0;
    Clear();
}

EDataHeader::~EDataHeader()
{
    Clear();
}

void EDataHeader::Clear()
{
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x10 = 0;
    field_0xc = 0xFFFFFFFF;
    MainHeap()->Free(mName);
    mName = 0;
}

char *EDataHeader::GetName()
{
    return mName;
}
