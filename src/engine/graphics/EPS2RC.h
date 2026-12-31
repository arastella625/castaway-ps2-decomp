#ifndef ENGINE_GRAPHICS_EPS2RC_H
#define ENGINE_GRAPHICS_EPS2RC_H

#pragma interface

#include "engine/graphics/ERC.h"

// The render states a list needs, kept here until something is drawn. Two blocks, because the
// second starts at an odd word and is copied on its own.
struct EPS2RCModes {
    u8 pad_0x0[0x170];
    u32 mGeometryModes;  // 0x170
    u32 mRasterModes[4]; // 0x174  per texture stage; at least two are used
    u8 pad_0x184[0xC];
} __attribute__((aligned(16)));

struct EPS2RCTexture {
    int field_0x0;
    ETexture *mTexture; // 0x4
    int field_0x8;
};

struct EPS2RCTextures {
    u8 pad_0x0[0x20];
    EPS2RCTexture mStages[2]; // 0x20
}; // 0x38 bytes: SaveState copies that many

struct EPS2RCState {
    EPS2RCModes mModes;       // 0x000
    EPS2RCTextures mTextures; // 0x190
};

// The PS2's render context, between ERC and the two classes whose destructors are 0x434378 and
// 0x437130 (vtable 0x5041B8). It overrides only the state methods: where ERC would record a
// command for each, this keeps the state and a mask of what changed. Our name, after EPS2Engine;
// the Wii's counterpart is ENgcRC, but that one overrides other methods.
class EPS2RC : public ERC {
public:
    EPS2RCModes mModes;       // 0x070
    u32 mChanged;             // 0x200  bit 3 modes, bit 5 textures; RestoreState sets eight
    EPS2RCTextures mTextures; // 0x204
    EPS2RCState mSaved[2];    // 0x240
    int mNumSaved;            // 0x5E0

    EPS2RC();
    void SetShadowModes(); // 0x437BE0  the blend and test registers a shadow is drawn with. Name ours
    // Draws a list whose pieces each name the bones they need, whose matrices it sends first. Only
    // the trees' branches use it. Name ours.
    void DisplayListSkinned(EDL *dl); // 0x41EAC0
    virtual ~EPS2RC();                               // 0x431410
    virtual void Texture(ETexture *texture, int stage); // 0x435E30
    virtual void EnableGeometryModes(u32 modes);     // 0x435E98
    virtual void DisableGeometryModes(u32 modes);    // 0x435EC0
    virtual void SetGeometryModes(u32 modes);        // 0x435EE0
    virtual void EnableRasterModes(u32 modes, int stage);  // 0x435F00
    virtual void DisableRasterModes(u32 modes, int stage); // 0x435F28
    virtual void SetRasterModes(u32 modes, int stage);     // 0x435F58
    virtual void SaveState();                        // 0x435F80
    virtual void RestoreState();                     // 0x436050
};

// The PS2 context that records mode 1 lists, the ones a model keeps (vtable 0x503BB0, destructor
// 0x437130). Only what a caller needs is declared. All its names are ours.
class EPS2ModelRC : public EPS2RC {
public:
    virtual void VirtualSlot93(); // 0x4379C8; pure in EPS2RC
    // TriStrip for a strip whose packets the model file already holds.
    virtual void TriStripPacked(void *packets, int count, const s16 *positions, const s16 *uvs,
                                const u8 *colors, const s8 *normals, const u8 *matrixIds, s16 **morphs,
                                bool twoUvs); // 0x429808
};

#endif
