#include "base/core/EThreadMutex.h"

ESyncObject::ESyncObject()
{
}

ESyncObject::~ESyncObject()
{
}

// Wii: drops the count and calls the plain form.
bool ESyncObject::Release(u32 count, u32 *previous)
{
    return Release();
}
