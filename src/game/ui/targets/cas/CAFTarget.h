#ifndef GAME_UI_TARGETS_CAS_CAFTARGET_H
#define GAME_UI_TARGETS_CAS_CAFTARGET_H

#include "common/BitFlags.h"
#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: CAFTarget, a Create-a-Sim screen's UI target ("caf" in its Flash calls). Its vtable is
// not found yet, so only the plain members matched are declared. Wii's fields from +0x11C are
// PS2's from +0x100.
class CAFTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x78];
    BitFlags<u32> mFlags; // 0x100  Wii 0x11C; bit 14 while the screen is shown

    void HideFlashUIScreen();    // 0x2934A8
    void RefreshFlashUIScreen(); // 0x293508
};

#endif
