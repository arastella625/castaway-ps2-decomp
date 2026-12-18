#ifndef GAME_LEVEL_EISTATICMODEL_H
#define GAME_LEVEL_EISTATICMODEL_H

#include "common/types.h"
#include "common/EVec3.h"
#include "engine/graphics/EInstance.h"

class EResource;

// Wii: EIStaticModel, a placed model. Only what GetInstName reads is declared; like
// EIFloor's, GetInstName is probably a virtual of EInstance, which is not laid out yet.
class EIStaticModel {
public:
    u8 pad_0x0[0x110];
    EMat4 mOrient;           // 0x110  Wii: GetOrient
    u8 pad_0x150[0x20];
    u32 mModifiableColor;    // 0x170  Wii +0x160: ModifyColor, GetModifiableColor
    u8 pad_0x174[0x8];
    EResource *mModel;       // 0x17c  Wii +0x16C, GetModel

    void GetOrient(EMat4 &mat) const { mat = mOrient; }
    enum ERenderPassReplaceTexture { RENDER_PASS_REPLACE_TEXTURE_0 };

    const char *GetInstName(EInstance::InstType &type); // 0x194520
    // 0x17F760. SimModelPart::ApplySkin: the model's own texture, then a shader and its texture.
    void ReplaceBaseTexture(class ERTexture *texture, u32 shader, class ERTexture *altTexture,
                            ERenderPassReplaceTexture pass);
    void ModifyColor(u32 color);
    u32 GetModifiableColor();
};

// Wii: EIStaticSubModel, one piece of a static model.
class EIStaticSubModel {
public:
    u8 pad_0x0[0xb0];
    EResource *mModel;       // 0xb0  Wii +0xA8

    const char *GetInstName(EInstance::InstType &type); // 0x194E88
};

#endif
