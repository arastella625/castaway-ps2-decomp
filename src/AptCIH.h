#ifndef APTCIH_H
#define APTCIH_H

#pragma interface

#include "AptValueGC.h"

// Wii: AptCIH (AptCIH.cpp), a character instance: a placed movie clip, button or text field.
// The Wii vtable overrides most of AptValue's slots and IsGarbageCollected comes from
// AptValueGC. Only what callers use is declared.
class AptCIH : public AptValueGC {
public:
    void decZombieCount(); // 0x38D120
};

#endif
