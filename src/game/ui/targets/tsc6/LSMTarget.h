#ifndef GAME_UI_TARGETS_TSC6_LSMTARGET_H
#define GAME_UI_TARGETS_TSC6_LSMTARGET_H

#include "common/types.h"

// Wii: LSMTarget, the lot selection map. Only the functions decompiled so far are declared, as
// plain member functions.
class LSMTarget {
public:
    const u16 *GetLotName(int lot);
};

#endif
