#include "game/simulator/core2/RelMatrixImpl.h"

#include "common/ReconBuffer.h"

inline void RelArray::DoStreamInline(ReconBuffer *buffer, int version)
{
    if (version >= 1)
        buffer->Recon32(&mKey, 1);
    DoContainerStream(*this, mValues.begin(), buffer, version);
}

// The bytes are counted once, not turned into a count and back as in the general one.
namespace eastl {
inline RelArray **copy(RelArray **first, RelArray **last, RelArray **result)
{
    const unsigned int size = (char *)last - (char *)first;
    return (RelArray **)((char *)memcpy(result, first, size) + size);
}
}

// The one instance, for RelMatrixImpl::DoStream. Each pointer has a flag before it: 0 for null.
template <>
void DoPtrVectorStream(eastl::vector<RelArray *, eastl::allocator> &items, ReconBuffer *buffer, int version)
{
    RelArray **it;
    int count = items.size();
    buffer->Recon32(&count, 1);
    if (items.size() < (unsigned int)count)
        items.DoInsertValues(items.end(), count - items.size(), 0);
    while (items.size() > (unsigned int)count) {
        it = items.end() - 1;
        delete *it;
        items.erase(it, it + 1);
    }
    for (it = items.begin(); it != items.end(); ++it) {
        int present = *it != 0;
        buffer->Recon32(&present, 1);
        if (present && *it == 0) {
            *it = new RelArray;
        } else if (!present && *it) {
            delete *it;
            *it = 0;
        }
        if (present)
            (*it)->DoStreamInline(buffer, version);
    }
}
