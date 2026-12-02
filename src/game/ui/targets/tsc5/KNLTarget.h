#ifndef GAME_UI_TARGETS_TSC5_KNLTARGET_H
#define GAME_UI_TARGETS_TSC5_KNLTARGET_H

#include "common/types.h"

// Wii: KNLTarget, the pet kennel screen. Only the functions decompiled so far are declared, as
// plain member functions; the fields are only the ones they touch.
class KNLTarget {
public:
    u8 pad_0x0[0xbc];
    int mDays; // 0xbc  Wii +0xCC; the name is ours

    // Wii: m_sCostPerKennelDay, pet points per day.
    static int m_sCostPerKennelDay; // 0x499C68

    int PetPointsToSpend();
    char *GetVariable(const char *name); // 0x2D2ED0
};

#endif
