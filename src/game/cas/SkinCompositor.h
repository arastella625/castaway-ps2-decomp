#ifndef GAME_CAS_SKINCOMPOSITOR_H
#define GAME_CAS_SKINCOMPOSITOR_H

#pragma interface

#include "common/types.h"

class CasSimDescription;
class ERTexture;
class ETexture;
struct TextureBlendInfo;

// Wii: SkinCompositor, which builds a Sim's skin texture in a square scratch texture and a
// byte buffer of the same size.
class SkinCompositor {
public:
    ETexture *mTexture;   // 0x00  made once, by InitScratchpadTextures
    u32 *mPixels;         // 0x04  32 bits a pixel; GetFinalReflectionMask fills in the alpha
    u8 *mBuffer;          // 0x08  size * size bytes
    ERTexture *mTarget;   // 0x0c  the texture CreateSkin was asked to fill
    u32 field_0x10;       // 0x10
    u16 mSize;            // 0x14
    u8 mLocation;         // 0x16  CreateSkin's second argument
    int mPalettized;      // 0x18  the target has palette entries, so it takes 8-bit pixels
    bool mForGame;        // 0x1c  use the smaller in-game size

    // SimTexturePart::Composite has these two and CreateSkinQuadrantHiRes inlined; SkinCompositor.cpp
    // keeps the functions (#pragma implementation).
    SkinCompositor() // 0x1472B0
        : mTexture(0), mPixels(0), mBuffer(0), mTarget(0), field_0x10(0), mSize(0x100), mLocation(0),
          mPalettized(0), mForGame(0)
    {
        Reset(0);
    }
    ~SkinCompositor() { Reset(0); } // 0x147308
    void Reset(u16 size);                  // 0x136350  Wii's name
    void InitScratchpadTextures(u16 size); // 0x1473F0
    void CreateSkin(ERTexture *target, u8 location, CasSimDescription &description, bool forGame);
    // Wii's name: the whole quadrant at Create-a-Sim's size.
    void CreateSkinQuadrantHiRes(ERTexture *target, u8 location, CasSimDescription &description) // 0x147350
    {
        CreateSkin(target, location, description, false);
    }
    // Wii's names. The first copies a map that was made before, if it has the right size.
    inline bool CreateSkinQuadrantPrecomposited(ERTexture *target, u32 id, bool highRes);
    void CreateSkinQuadrantLoRes(ERTexture *target, u8 location, CasSimDescription &description)
    {
        CreateSkin(target, location, description, true);
    }
    void InitSkinTexture();                                          // 0x1474A8
    void LoadAllTextureLayers(const CasSimDescription &description); // 0x136448
    void BlendTexture(const TextureBlendInfo &info);                 // 0x1366F8
    void FinalizeSkinTexture();                                      // 0x1474F0
    void GetFinalReflectionMask();                                   // 0x147538
};

#endif
