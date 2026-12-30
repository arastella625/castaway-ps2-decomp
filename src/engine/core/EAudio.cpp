#include "engine/core/EAudio.h"
#include "game/level/EResourceManager.h"

EPMDesc::EPMDesc(u32 streamID, bool loop)
{
    mStreamID = streamID;
    field_0x8 = -1;
    mLoop = loop;
    field_0x4 = 0;
    field_0x10 = false;
}

EPMDesc::EPMDesc(const char *name, bool loop)
{
    mStreamID = EResourceManager::CalcId(name, true);
    field_0x8 = -1;
    mLoop = loop;
    field_0x4 = 0;
    field_0x10 = false;
}
