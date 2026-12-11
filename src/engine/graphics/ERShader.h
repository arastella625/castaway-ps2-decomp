#ifndef ENGINE_GRAPHICS_ERSHADER_H
#define ENGINE_GRAPHICS_ERSHADER_H

#pragma interface

#include "game/level/EResource.h"

class ERC;

// Wii: EShader, what a shader resource builds for the renderer. Only the slot Select calls is
// declared; its fields come before the vptr at +0x4C.
class EShader {
public:
    u8 pad_0x0[0x4c];

    virtual ~EShader();
    virtual void Select(ERC *erc, u32 a);
};

// Wii: ERShader, a resource (IconItem::ReleaseShader drops one with EResource::DelRef).
// Only what the decompiled code uses is declared.
class ERShader : public EResource {
public:
    EShader *mShader;    // 0x14
    ERShader *mOriginal; // 0x18  the shader this one copies, when it has none of its own. Name ours.
    u8 pad_0x1c[0x28];
    int mKind;  // 0x44  2 when it has several states (Wii's SupportsMultiShaderStates). Name ours.
    u8 pad_0x48[0x18];
    int mFlags; // 0x60  bit 2 while a change of state is pending. Name ours.

    // Wii: GetShader and Select, inlined on PS2 (TheSimsMemCardCheckState::Draw).
    EShader *GetShader()
    {
        if (mShader)
            return mShader;
        if (mOriginal)
            return mOriginal->mShader;
        return 0;
    }
    void Select(ERC *erc, u32 a) { GetShader()->Select(erc, a); }

    // Wii's names; the first two are inlined on PS2 (UI2D::AddEntry).
    bool SupportsMultiShaderStates() { return mKind == 2; }
    bool IsStateChangePending() { return (mFlags >> 2) & 1; }
    int SetShaderASyncForState(int state); // 0x455638
    u32 GetMultiShaderStateID(int state);  // 0x4555B8
    static void SetDefaultShaderState(int state); // 0x4554C0
};

#endif
