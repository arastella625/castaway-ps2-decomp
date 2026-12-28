// ERoomWall's operator delete is inlined in its destructor and out of line for EFenceWall's.
#define EROOMWALL_OUT_OF_LINE
#include "game/ERoomWall.h"

void ERoomWall::operator delete(void *block)
{
    MainHeap()->Free(block);
}
