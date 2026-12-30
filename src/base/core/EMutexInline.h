#ifndef BASE_CORE_EMUTEXINLINE_H
#define BASE_CORE_EMUTEXINLINE_H

// EMutex's constructor and destructor as inlines, for the files where the game inlines them into
// an owner's (EThreadMutex's and ProtectedAllocPool's). EMutex.cpp and EThreadMutex.cpp keep the
// out-of-line copies and do not include this.
#include "base/core/EThreadMutex.h"

inline EMutex::EMutex()
{
    mSem.Create(1, -1);
}

inline EMutex::~EMutex()
{
}

#endif
