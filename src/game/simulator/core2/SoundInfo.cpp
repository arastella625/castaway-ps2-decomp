#include "game/simulator/core2/SoundInfo.h"

ObjectDataID SoundInfo::GetDataID() const
{
    return mDataID;
}

// Unlike the slot list's, these copy through the text: copy(const char *) of c_str().
int SoundInfo::GetResourceName(StringBuffer &name) const
{
    name.copy(((const StringBuffer *)mResourceName)->c_str());
    return 1;
}

int SoundInfo::SetResourceName(const StringBuffer &name)
{
    ((StringBuffer *)mResourceName)->copy(name.c_str());
    return 1;
}
