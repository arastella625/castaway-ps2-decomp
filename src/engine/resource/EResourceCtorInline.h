#ifndef ENGINE_RESOURCE_ERESOURCECTORINLINE_H
#define ENGINE_RESOURCE_ERESOURCECTORINLINE_H

// EResource's constructor as an inline, for the subclasses whose constructors inline it
// (ERMovie's at 0x454B88 and ERQuickdata's at 0x454E60). engine/resource/EResource.cpp keeps
// the out-of-line copy (0x452410) and does not include this.
#include "game/level/EResource.h"

inline EResource::EResource() : mRefCount(1)
{
    field_0x10_a = 0;
    field_0x10_b = 1;
    field_0x10_c = 0;
    mManager = 0;
    field_0x8 = 0;
    field_0xe = 0;
}

#endif
