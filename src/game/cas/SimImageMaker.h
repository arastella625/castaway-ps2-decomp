#ifndef GAME_CAS_SIMIMAGEMAKER_H
#define GAME_CAS_SIMIMAGEMAKER_H

#pragma interface

#include "common/EVec3.h"
#include "engine/graphics/ELights.h"
#include "common/types.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimDescription.h"

class EIStaticModel;
class E3DWindow;
class ERC;
class ERTexture;
class EShader;
class ETexture;
class SimModelTSC6;

// Wii: CharacterImageMaker, what draws a character into a texture. PS2 vtable 0x4AB3E8, with
// only the destructor and RenderCharacter defined. The offsets are the Wii's plus 4 from the
// controller on, less the vptr.
class CharacterImageMaker {
public:
    u32 mWidth;                      // 0x000  0x20 unless OverrideImageSize changes it
    u32 mHeight;                     // 0x004
    u32 mDepth;                      // 0x008  8 bits a pixel
    int field_0xc;                   // 0x00c
    int field_0x10;                  // 0x010
    EAnimController mAnimController; // 0x014
    Character::eSpecies mSpecies;    // 0x0c4
    EShader *mShader;                // 0x0c8  0 for the models' own
    ELights mLights;                 // 0x0cc
    EVec3 field_0x1c4;               // 0x1c4
    EVec3 field_0x1d0;               // 0x1d0
    EVec3 field_0x1dc;               // 0x1dc
    f32 field_0x1e8;                 // 0x1e8  14 by default
    u32 mAnimID;                     // 0x1ec  the pose
    ERTexture *mBackground;          // 0x1f0  a reference, from OverrideBackground
    SimModelTSC6 *mModel;            // 0x1f4

    CharacterImageMaker();                                      // 0x134D38
    virtual ~CharacterImageMaker();                             // 0x146E30
    virtual void Reset() = 0;
    virtual void SetModel(Character::eBodyPart part, const EIStaticModel *model) = 0;
    virtual void SetPortraitModels() = 0;
    virtual void SetSpecies(Character::eSpecies species) = 0;
    virtual void RenderCharacter(ERC *erc);                     // 0x146F00
    virtual int Init() = 0;
    virtual void Shutdown() = 0;
    virtual void PoseCharacter(ERC *erc) = 0;

    void OverrideImageSize(u32 width, u32 height, u32 depth); // 0x146E88
    // Its body, inlined in CreateImage32x32.
    void OverrideImageSizeInline(u32 width, u32 height, u32 depth)
    {
        mWidth = width;
        mHeight = height;
        mDepth = depth;
    }
    void OverrideBackground(u32 background);                  // 0x146E98
    // Wii: these four are functions, inlined on PS2 (SimBodyPart::CreateIcon).
    void OverrideCamera(const EVec3 &pos, const EVec3 &target, const EVec3 &up, f32 a)
    {
        field_0x1c4 = pos;
        field_0x1d0 = target;
        field_0x1dc = up;
        field_0x1e8 = a;
    }
    void OverridePose(u32 anim) { mAnimID = anim; }
    void SetUseShadowMapAsRenderSurface(bool use) { field_0x10 = use; }
    inline void OverrideBackgroundInline(u32 background);
    void InitWindow(E3DWindow &window, ERC *erc);             // 0x135220
    ETexture *CreateImage(bool a);                            // 0x134E78
    ETexture *CreateImage32x32(bool a);                       // 0x135D70
    ETexture *CopyToFinalImage(ETexture *image, bool a);      // 0x1353F0

    static const u8 kClearPinkArray[4]; // 0x4AA680, Wii's name
    static const u8 kCatalogBackgroundColorArray[4]; // 0x4AA688, Wii's name
};

// Wii: SimImageMaker, the one for Sims. PS2 vtable 0x4AB390.
class SimImageMaker : public CharacterImageMaker {
public:
    const EIStaticModel *mModels[15]; // 0x1fc  one per body part index
    u8 pad_0x238[0x8];                // 0x238  by CasSimRenderer::CreateImage's stack frame

    static const u32 kSkeletonID[2];    // 0x4AA698  the same; Wii's name
    static const u32 kDefaultAnimID[2]; // 0x4AA690  by the species' index

    SimImageMaker(SimModelTSC6 *model);                // 0x146F58
    virtual ~SimImageMaker();                          // 0x146FA8
    virtual void Reset();                              // 0x147080
    virtual void SetModel(Character::eBodyPart part, const EIStaticModel *model); // 0x1470D0
    virtual void SetPortraitModels();                  // 0x147220
    virtual void SetSpecies(Character::eSpecies species); // 0x147228
    virtual void RenderCharacter(ERC *erc);            // 0x147268
    virtual int Init();                                // 0x147010
    virtual void Shutdown();                           // 0x147030
    virtual void PoseCharacter(ERC *erc);              // 0x136208

    void SetToDefaultValues();                         // 0x135FF0
    void SetImageModels(Sim::eImageModelSetType type); // 0x147138
};

#endif
