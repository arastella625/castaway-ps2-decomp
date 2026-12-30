#include "engine/resource/ERAudioStream.h"

ERAudioStream::~ERAudioStream()
{
}

void ERAudioStream::operator delete(void *block)
{
    MainHeap()->Free(block);
}
