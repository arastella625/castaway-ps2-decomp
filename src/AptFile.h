#ifndef APTFILE_H
#define APTFILE_H

#include "EAStringC.h"

// Wii: AptFile, a movie file; only what callers use.
class AptFile {
public:
    int mRefCount;   // 0x0: AptSharedPtrIncRef counts it
    EAStringC mName; // 0x4

    const EAStringC &GetName() const { return mName; }
};

#endif
