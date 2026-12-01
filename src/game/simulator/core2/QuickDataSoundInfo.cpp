#include "game/simulator/core2/QuickDataSoundInfo.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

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

int QuickDataSoundInfo::LoadFromDataID(const ObjectDataID &id)
{
    mDataID = id;
    ((StringBuffer *)mResourceName)->erase();
    ResFileData *data = GetObjectFolder()->GetFileByID(id.GetNamespaceID())->GetResFileData();
    if (data == 0)
        return 0;
    const SndInfo *found = FindRes<const SndInfo>(data->mSounds.begin(), data->mSounds.end(), id.GetResourceID());
    if (found) {
        field_0x4c = found->field_0x4;
        return 1;
    }
    field_0x4c = 0;
    return 0;
}
