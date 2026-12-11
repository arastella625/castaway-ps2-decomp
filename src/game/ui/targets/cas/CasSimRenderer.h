#ifndef GAME_UI_TARGETS_CAS_CASSIMRENDERER_H
#define GAME_UI_TARGETS_CAS_CASSIMRENDERER_H

#include "common/BitFlags.h"
#include "common/types.h"

// Wii: CasSimRenderer, one Sim drawn on a Create-a-Sim screen. Only the flags are declared:
// Wii's SetUseFidgetAnimations sets bit 2 of the word at +0x114, PS2's inlined copy the word
// at +0x118 (CAFTarget::SetFidgetModeForAllSims). The Wii emits it in the ui/targets/cas
// unity, so the declaration lives here until the class gets its own header. Names ours.
class CasSimRenderer {
public:
    u8 pad_0x0[0xf4];
    f32 mRotation;        // 0xf4  Wii 0xF0 (SetCharacterRotation)
    u8 pad_0xf8[0x20];
    BitFlags<u32> mFlags; // 0x118  bit 2: fidget animations

    void FreezeSimAnimations(); // 0x1451C0
    void SetCharacterRotation(f32 rotation) { mRotation = rotation; }
    void SetUseFidgetAnimations(bool use) { mFlags.setFlag(2, use); }
};

#endif
