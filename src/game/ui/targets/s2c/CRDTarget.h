#ifndef GAME_UI_TARGETS_S2C_CRDTARGET_H
#define GAME_UI_TARGETS_S2C_CRDTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: CRDTarget, the credits screen in s2c ("CRD"). Its vtable is not found yet, so only the
// plain members matched are declared. The Wii's byte flags are 4-byte bools here. Names ours.
class CRDTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x4];
    bool mShown;       // 0x8c  Wii 0xA5
    bool mTweening;    // 0x90  Wii 0xA6
    u32 pad_0x94;
    int field_0x98;    // 0x98  Wii 0xA8, cleared by ShowPhoto

    void HideCredits();     // 0x2BA290
    void ShowPhoto();       // 0x2BA448
    void HidePhoto() const; // 0x2BA4B8
};

#endif
