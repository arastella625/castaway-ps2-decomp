#include "common/eastl.h"

class cXObject;

// Wii: IObjectList, a vector of objects: InfluenceMap's lists.
class IObjectList : public eastl::vector<cXObject *, eastl::allocator> {
public:
    void RemoveAll();
};

void IObjectList::RemoveAll()
{
    typedef eastl::vector<cXObject *, eastl::allocator> Base;
    (Base(eastl::allocator("IObjectList"))).swap(*this);
}
