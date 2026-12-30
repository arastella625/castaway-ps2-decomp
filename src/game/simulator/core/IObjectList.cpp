#include "game/simulator/core/InfluenceMap.h"

typedef eastl::vector<cXObject *, eastl::allocator> ObjectVector;

// Swaps with an empty vector, so the memory goes too.
void IObjectList::RemoveAll()
{
    ObjectVector empty = ObjectVector(eastl::allocator());
    empty.swap(*this);
}
