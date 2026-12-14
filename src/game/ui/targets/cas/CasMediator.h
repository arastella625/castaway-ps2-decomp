#ifndef GAME_UI_TARGETS_CAS_CASMEDIATOR_H
#define GAME_UI_TARGETS_CAS_CASMEDIATOR_H

#include "common/types.h"

class CasSimDescription;
class CASTargetTSC6;
class CAFTarget;

// Wii: CasMediator, which passes Create-a-Sim events between the listeners. Only the mode is
// declared: Wii's GetCasMode reads +0x30 (the vptr first there), PS2's inlined copies +0x2C
// (CASTargetTSC6::IsViewingMirror, EnterCASEditMode). The Wii emits GetCasMode in the
// ui/targets/cas unity, so the declaration lives here until the class gets its own header.
class CasMediator {
public:
    u8 pad_0x0[0x1c];
    CASTargetTSC6 *mNavTarget; // 0x1c  Wii: GetNavTarget and SetNavTarget(CASTargetTSC6 *)
    CAFTarget *mCAFTarget; // 0x20  Wii GetCAFTarget, inlined on PS2 (CasSceneDefault::PlayClosingSequence)
    u8 pad_0x24[0x8];
    int mCasMode; // 0x2c  3 is the mirror; 9 makes EnterCASEditMode open screen 6

    int GetCasMode() const { return mCasMode; }
    CAFTarget *GetCAFTarget() { return mCAFTarget; }
    CasSimDescription *GetEditSimDescription(); // 0x142EE8, 0 when no Sim is being edited
};

#endif
