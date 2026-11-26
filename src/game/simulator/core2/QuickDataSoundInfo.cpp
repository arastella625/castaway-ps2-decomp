#include "game/simulator/core2/QuickDataSoundInfo.h"

int QuickDataSoundInfo::LoadFromIndex(u32 a, int b)
{
    return 0;
}

int QuickDataSoundInfo::SaveDataByID(const ObjectDataID &a)
{
    return 0;
}

int QuickDataSoundInfo::GetDataSourceType() const
{
    return 1;
}

int QuickDataSoundInfo::LoadOnlyNameAndIDFromIndex(u32 a, int b)
{
    return 0;
}

int QuickDataSoundInfo::AddRef()
{
    return ++field_0x58;
}

int QuickDataSoundInfo::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x6bf17876:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int QuickDataSoundInfo::Release()
{
    if (--field_0x58 != 0)
        return field_0x58;
    delete this;
    return 0;
}

QuickDataSoundInfo::~QuickDataSoundInfo()
{
}
