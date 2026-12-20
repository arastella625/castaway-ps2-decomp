#ifndef GAME_LEVEL_EISTATICMODEL_H
#define GAME_LEVEL_EISTATICMODEL_H

#include "common/types.h"
#include "common/EVec3.h"
#include "common/EBoundSphere.h"
#include "engine/graphics/EInstance.h"
#include "engine/resource/ERModel.h"
#include "base/core/engine/dependencies/EAHeap.h"

class EAnimController;
class EResource;

// Wii: EIStaticModel, a placed model. Only what decompiled code reads is declared. It is an
// EInstance, whose PS2 constructor (0x17C920) puts EStorable at 0 and EBaseInstance at 4 with
// that part's vtable pointer at 0x18; EInstance is not laid out yet, so the virtuals here are
// declared as plain members. The PS2 vtables are 0x4B3070 (EStorable part) and 0x4B3028
// (EBaseInstance part): GetBoundSphere sits in the second's sixth slot.
class EIStaticModel {
public:
    // One shader of the model per entry, in sub-model order (EMidLotInstance has the same).
    struct Digest {
        u32 field_0x0;
        EResource *mShader; // 0x04  ChangeShader swaps it, DeallocateModel drops it
        u32 pad_0x8[2];
    };

    u8 pad_0x0[0x4];
    f32 mFade;               // 0x004  EBaseInstance's (EInstance puts EStorable at 0 and it at 4).
                             //        Wii: GetInstAlpha; EIWallPart::IsOpaque
    u8 pad_0x8[0x24];
    int mPortalType;         // 0x02c  EInstance's; SetModel clears it where the Wii calls
                             //        SetPortalType(0)
    u8 pad_0x30[0x4];
    // EInstance's (Wii +0x2C and +0x38): who answers GetLocationId, and what it is passed.
    void (*mLocationFunc)(void *data, int a, s16 &id, s16 &sub); // 0x034
    u8 pad_0x38[0x8];
    void *mLocationData;     // 0x040
    u8 pad_0x44[0x4c];
    EMat4 mMatrix;           // 0x090  Wii +0x80: the orientation, scaled by the model's scale
    u8 pad_0xd0[0x40];
    EMat4 mOrient;           // 0x110  Wii +0x100: GetOrient
    EBoundSphere mBoundSphere; // 0x150  GetBoundSphere
    u8 pad_0x160[0xc];
    u32 mModelID;            // 0x16c  Wii +0x15C: SetModel. Name ours
    u32 mModifiableColor;    // 0x170  Wii +0x160: ModifyColor, GetModifiableColor
    Digest *mDigests;        // 0x174  Wii +0x164
    int mNumDigests;         // 0x178  Wii +0x168
    ERModel *mModel;         // 0x17c  Wii +0x16C, GetModel
    int field_0x180;         // 0x180  Wii +0x170, a byte there: SetModel's bool

    void GetOrient(EMat4 &mat) const { mat = mOrient; }
    // Wii: EInstance::GetLocationId, out of line there.
    void GetLocationId(s16 &id, s16 &sub)
    {
        if (mLocationFunc)
            mLocationFunc(mLocationData, 0, id, sub);
        else
            id = sub = 0;
    }
    enum ERenderPassReplaceTexture { RENDER_PASS_REPLACE_TEXTURE_0 };

    const char *GetInstName(EInstance::InstType &type); // 0x194520
    // 0x17F760. SimModelPart::ApplySkin: the model's own texture, then a shader and its texture.
    void ReplaceBaseTexture(class ERTexture *texture, u32 shader, class ERTexture *altTexture,
                            ERenderPassReplaceTexture pass);
    void ModifyColor(u32 color);
    u32 GetModifiableColor();
    void GetBoundSphere(EBoundSphere &sphere); // 0x193FF0  (the name list's "Write")
    void SetModel(u32 id, bool b, EInstance *parent, EAnimController *anim); // 0x1940B0
    void SetOrient(const EMat4 &orient);       // 0x1940E0
    bool HasModifiableColor();                 // 0x1944E8
    void Setup(EInstance *parent, EAnimController *anim); // 0x17E638
    void SetupBounds();                        // 0x17ED48
    void BuildDigests();                       // 0x17EB08
    void DeallocateModel();                    // 0x194018
    void RebuildShaders();                     // 0x1943F8
    // Wii's name: swaps one shader id of the model for another. EIWallPart::ChangeWallpaper.
    void ChangeShader(u32 oldShader, u32 newShader); // 0x1942D8
};

// Wii: EIStaticSubModel, one piece of a static model.
class EIStaticSubModel {
public:
    u8 pad_0x0[0x80];
    int mSubModelIndex;      // 0x80  Wii +0x78: which of the model's sub-models. Name ours
    u8 pad_0x84[0x1c];
    u32 mModelID;            // 0xa0  Wii +0x98: SetupModel's AddRef. Name ours
    u32 mModifiableColor;    // 0xa4  Wii +0x9C, as EIStaticModel's
    EIStaticModel::Digest *mDigests; // 0xa8  Wii +0xA0
    int mNumDigests;         // 0xac  Wii +0xA4
    ERModel *mModel;         // 0xb0  Wii +0xA8

    // Wii: an out-of-line DeallocateModel; PS2 inlines it into SetupModel.
    void DeallocateModel()
    {
        if (mModel) {
            mModel->DelRef();
            mModel = 0;
        }
        for (int i = 0; i < mNumDigests; i++)
            mDigests[i].mShader->DelRef();
        mNumDigests = 0;
        MainHeap()->Free(mDigests);
        mDigests = 0;
        mModifiableColor = 0;
    }
    void SetupModel();       // 0x1948D0  (the name list calls it DeallocateModel)
    void RebuildShaders();   // 0x194BA0  vtable 0x4B22BC
    void BuildDigests();     // 0x180148  Wii: what SetupModel and RebuildShaders call last

    const char *GetInstName(EInstance::InstType &type); // 0x194E88
};

#endif
