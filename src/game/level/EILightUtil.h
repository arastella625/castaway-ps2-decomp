#ifndef GAME_LEVEL_EILIGHTUTIL_H
#define GAME_LEVEL_EILIGHTUTIL_H

#include "base/core/EStream.h"
#include "common/EBound3.h"
#include "game/EHouse.h"
#include "game/level/EILight.h"

#define FLT_MAX 3.40282347e+38F

// What the light classes' files share: functions on Wii, inlined on PS2. A bool is a word here
// and a byte in the stream.
static inline EStream &operator<<(EStream &stream, const bool &value)
{
    u8 byte = value ? 1 : 0;
    stream.Write(&byte, 1);
    return stream;
}
static inline EStream &operator>>(EStream &stream, bool &value)
{
    u8 byte;
    stream.Read(&byte, 1);
    value = byte != 0;
    return stream;
}

// EInstance::SetBounds (0x193108), which some files contain and some call.
static inline void SetBoundsInline(EInstance *instance, const EBound3 &bounds)
{
    if (instance->mLevel)
        instance->mLevel->SetBounds(instance, bounds);
    else
        instance->mBounds = bounds;
}

#endif
