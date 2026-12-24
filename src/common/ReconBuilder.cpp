#include "common/ReconBuffer.h"

void ReconBuffer::EnableCompression() { mCompressed = 1; }

void ReconBuilder::Swizzle(void *data, int)
{
    *(u8 *)data = 1;
    Swizzle4((u8 *)data + 4);
    Swizzle4((u8 *)data + 8);
}
