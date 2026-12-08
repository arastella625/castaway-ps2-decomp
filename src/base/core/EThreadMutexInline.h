#ifndef BASE_CORE_ETHREADMUTEXINLINE_H
#define BASE_CORE_ETHREADMUTEXINLINE_H

// EThreadMutex's destructor as an inline, for the files where the game inlines it into an
// owner's destructor (EResourceManager's at 0x4121D8 stores its vtable and runs both
// ~EMutex calls in its own body). base/core/EThreadMutex.cpp keeps the out-of-line copy
// (0x3DC4C0) and does not include this.
#include "base/core/EThreadMutex.h"

inline EThreadMutex::~EThreadMutex()
{
}

#endif
