#include "game/simulator/core2/ObjectDataSlotDescList.h"

ObjectDataID ObjectDataSlotDescList::GetDataID() const
{
    return mDataID;
}

ObjectDataSlotDescList::~ObjectDataSlotDescList()
{
}

int ObjectDataSlotDescList::GetResourceName(StringBuffer &name) const
{
    const StringBuffer &mine = *(const StringBuffer *)mResourceName;
    if (mine.length() == 0)
        return 0;
    name.copy(mine);
    return 1;
}

int ObjectDataSlotDescList::SetResourceName(const StringBuffer &name)
{
    ((StringBuffer *)mResourceName)->copy(name);
    return 1;
}
