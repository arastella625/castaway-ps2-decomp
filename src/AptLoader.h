#ifndef APTLOADER_H
#define APTLOADER_H

#include "AptSharedPtr.h"

// Wii: AptLoader, which loads movies; only what Apt.cpp's callers use is declared.
class AptLoader {
public:
    void CompleteLoad(AptSharedPtr<AptFile> file, void *a, void *b, void *c); // 0x397DA8
};

extern AptLoader *gpLoader; // 0x529940

#endif
