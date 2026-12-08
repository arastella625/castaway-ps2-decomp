#ifndef GAME_SIMULATOR_CORE_UIDIALOGINLINE_H
#define GAME_SIMULATOR_CORE_UIDIALOGINLINE_H

#include "game/simulator/core/UIDialog.h"

// UIDialog's destructor as the s2c unity saw it: inline, so the s2c targets that hold a UIDialog
// (R2LTarget, O2TTarget, M2MTarget) free its five strings in place, while ui/core, game/level
// and tsc5 call the out-of-line copy at 0x2BB530. That copy sits among the s2c functions, next
// to the vtable's other slots, so the s2c unity is where the vtable and the copy were emitted.
// Include this only from those s2c targets; UIDialog.cpp gives the out-of-line copy.
inline UIDialog::~UIDialog()
{
}

#endif
