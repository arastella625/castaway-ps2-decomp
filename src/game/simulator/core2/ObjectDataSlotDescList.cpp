#include "game/simulator/core2/ObjectDataSlotDescList.h"

ObjectDataSlotDescList::ObjectDataSlotDescList() : mResourceName(""), mDataID(0, 0)
{
}

ObjectDataID ObjectDataSlotDescList::GetDataID() const
{
    return mDataID;
}

ObjectDataSlotDescList::~ObjectDataSlotDescList()
{
}

int ObjectDataSlotDescList::GetResourceName(StringBuffer &name) const
{
    const StringBuffer &mine = mResourceName;
    if (mine.length() == 0)
        return 0;
    name.copy(mine);
    return 1;
}

int ObjectDataSlotDescList::SetResourceName(const StringBuffer &name)
{
    mResourceName.copy(name);
    return 1;
}
