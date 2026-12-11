#ifndef ENGINE_GRAPHICS_ERSHADER_H
#define ENGINE_GRAPHICS_ERSHADER_H

#include "game/level/EResource.h"

// Wii: ERShader, a resource (IconItem::ReleaseShader drops one with EResource::DelRef).
// Only what the decompiled code uses is declared.
class ERShader : public EResource {
public:
    u8 pad_0x14[0x30];
    int mKind;  // 0x44  2 when it has several states (Wii's SupportsMultiShaderStates). Name ours.
    u8 pad_0x48[0x18];
    int mFlags; // 0x60  bit 2 while a change of state is pending. Name ours.

    // Wii's names; the first two are inlined on PS2 (UI2D::AddEntry).
    bool SupportsMultiShaderStates() { return mKind == 2; }
    bool IsStateChangePending() { return (mFlags >> 2) & 1; }
    int SetShaderASyncForState(int state); // 0x455638
    u32 GetMultiShaderStateID(int state);  // 0x4555B8
    static void SetDefaultShaderState(int state); // 0x4554C0
};

#endif
