#ifndef GAME_SIMULATOR_CORE2_RECONCONTAINER_H
#define GAME_SIMULATOR_CORE2_RECONCONTAINER_H

#include "common/ReconBuffer.h"
#include "common/eastl.h"

// Wii: DoContainerStream's body: the count, the list cut or grown to it, then each value. The
// game has one copy per type, out of line; each is a specialization that calls this.
template <class T>
inline void StreamContainer(eastl::vector<T, eastl::allocator> &items, ReconBuffer *buffer, int version)
{
    int count = items.size();
    buffer->Recon32(&count, 1);
    int extra = items.size() - count;
    if (extra < 0)
        items.DoInsertValues(items.end(), count - items.size(), T());
    else if (extra > 0)
        items.erase(items.end() - extra, items.end());
    for (T *i = items.begin(); i != items.end(); ++i)
        i->DoStream(buffer, version);
}

#endif
