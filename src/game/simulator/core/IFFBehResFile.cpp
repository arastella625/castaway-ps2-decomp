#include "game/simulator/core/IFFResFile2.h"

// Wii: IFFNodeSize. The bytes of the first count resources of one type, headers included.
int IFFBehResFile::IFFNodeSize(u16 count, u32 type)
{
    int total = 0;
    for (u16 i = 1; i <= count; i++) {
        IFFResNode *node = mMap->GetIndNode(type, i, 0);
        if (node) {
            IFFHeader header;
            if (GetBlockHeaderInline(&header, node->mOffset) == 0)
                total += header.mSize;
        }
    }
    return total;
}