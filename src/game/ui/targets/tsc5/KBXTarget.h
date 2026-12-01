#ifndef GAME_UI_TARGETS_TSC5_KBXTARGET_H
#define GAME_UI_TARGETS_TSC5_KBXTARGET_H

#include "common/types.h"

// Wii: KBXTarget, the on-screen keyboard. Only the functions decompiled so far are declared, as
// plain member functions.
class KBXTarget {
public:
    char *GetVariable(const char *name);
    int GetLocalizable(const char *name);
};

#endif
