#ifndef GAME_LEVEL_EISTATICMODEL_H
#define GAME_LEVEL_EISTATICMODEL_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "common/EBoundSphere.h"
#include "engine/graphics/EInstance.h"
#include "engine/resource/ERModel.h"
#include "game/level/DigestGeomShaderPtr.h"
#include "game/level/InstanceData.h"
#include "base/core/TArray.h"
#include "base/core/engine/dependencies/EAHeap.h"

class EAnimController;
class EResource;
struct EOrderTableData;

// Wii: EIStaticModel, a placed model. PS2 vtables 0x4B3070 (EStorable part) and 0x4B3028
// (EBaseInstance part). Only what decompiled code reads is declared.
class EIStaticModel : public EIGameInstance {
public:
    // One shader of the model per entry, in sub-model order (EMidLotInstance has the same).
    typedef DigestGeomShaderPtr Digest;

    EAnimController *mAnimController; // 0x080  Wii +0x78: RegisterFloor asks it for its nodes. Not set
                             //        by the constructor. Name ours
    u8 pad_0x84[0xc];
    EMat4 mMatrix;           // 0x090  Wii +0x80: the orientation, scaled by the model's scale
    EMat4 mAnimMatrix;       // 0xd0  Wii +0xC0: where ISimsObjectModel::DoAnimation animates from. Name ours
    EMat4 mOrient;           // 0x110  Wii +0x100: GetOrient
    InstanceData mData;      // 0x150  Wii +0x140: GetInstanceData
    int mMatsInDLs;          // 0x374  Wii +0x364: ERModel::AreMatsInDLs. New allocates 0x380 bytes

    static ETypeInfo m_typeInfo; // 0x5B80A8

    // Wii's name, inlined on PS2 (EIObjectMan::AddObject): bit 9 of the first shader's flags.
    bool IsSkydome() const
    {
        bool skydome = false;
        if (mData.mDigests && (mData.mDigests->mFlags & 0x200))
            skydome = true;
        return skydome;
    }

    EIStaticModel();                                 // 0x17E4B8
    void *operator new(unsigned int size);           // 0x1918F0
    void *operator new(unsigned int size, void *where); // 0x191930
    void operator delete(void *block) { MainHeap()->Free(block); }

    virtual void SafeDelete();                       // 0x191858
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x191890
    virtual const char *GetTypeName() const;         // 0x1918A0
    virtual u32 GetTypeKey() const;                  // 0x1918B0
    virtual u16 GetTypeVersion() const;              // 0x1918C0
    virtual ~EIStaticModel();                        // 0x193E10
    virtual void Read(EStream &stream);              // 0x193F78
    virtual void Write(EStream &stream);             // 0x193EA0
    virtual int VisibilityTest(E3DWindow &window);   // 0x1941D8
    virtual void Draw(ELevelDrawData &data);         // 0x17F018
    virtual void DrawShadow(ELevelDrawData &data);   // 0x17F520
    virtual void SetOrient(const EMat4 &orient);     // 0x1940E0
    virtual void RebuildShaders();                   // 0x1943F8
    virtual const char *GetInstName(InstType &type); // 0x194520
    virtual void RegisterFloor();                    // 0x17E7F0
    virtual void GetBoundSphere(EBoundSphere &sphere); // 0x193FF0  (the name list's "Write")
    virtual void GetPos(EVec3 &pos);                 // 0x191938
    virtual bool HasModifiableColor();               // 0x1944E8
    virtual void ModifyColor(u32 color);             // 0x194510
    virtual void RealizeShaderTuning();              // 0x194480
    virtual InstanceData *GetInstanceData();                // 0x191958
    virtual void DrawAsShadow(ELevelDrawData &data); // 0x17F378
    virtual u32 GetModifiableColor();                // 0x194518
    virtual void GetAnchorPos(EMat4 &mat, int index); // 0x191960

    // The level's order table calls it for each floor piece (RegisterFloor). Wii's name.
    static void AnimOrderTableCallback(ELevelDrawData &data, struct EOrderTableData *entry); // 0x194220

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                         // 0x1917E8
    static void Construct(EIStaticModel *object);    // 0x191810
    static void Destruct(EIStaticModel *object);     // 0x191838

    void GetOrient(EMat4 &mat) const { mat = mOrient; }
    EMat4 *GetDrawMatrix() { return &mMatrix; } // Wii's name; inlined on PS2
    ERModel *GetModel() const { return mData.mModel; } // the same
    enum ERenderPassReplaceTexture { RENDER_PASS_REPLACE_TEXTURE_0 };

    // 0x17F760. SimModelPart::ApplySkin: the model's own texture, then a shader and its texture.
    void ReplaceBaseTexture(class ERTexture *texture, u32 shader, class ERTexture *altTexture,
                            ERenderPassReplaceTexture pass);
    void SetModel(u32 id, bool b, EInstance *parent, EAnimController *anim); // 0x1940B0
    void Setup(EInstance *parent, EAnimController *anim); // 0x17E638
    void DrawImmediate(ERC *rc, EAnimController *anim); // 0x17FB18  Wii's name
    void DrawImmediateNoShader(ERC *rc, EAnimController *anim); // 0x17FCD0  Wii's name
    void SetupBounds();                        // 0x17ED48
    void BuildDigests();                       // 0x17EB08
    void DeallocateModel();                    // 0x194018
    void SetupModel(EInstance *parent, EAnimController *anim); // 0x17E9B0  Wii's name
    // DeallocateModel, inlined (SetupModel).
    void DeallocateModelInline()
    {
        if (mData.mModel) {
            mData.mModel->DelRef();
            mData.mModel = 0;
        }
        for (int i = 0; i < mData.mNumDigests; i++)
            mData.mDigests[i].mShader->DelRef();
        mData.mNumDigests = 0;
        MainHeap()->Free(mData.mDigests);
        mData.mDigests = 0;
        mData.mModifiableColor = 0;
    }
    // Wii's name: swaps one shader id of the model for another. EIWallPart::ChangeWallpaper.
    void ChangeShader(u32 oldShader, u32 newShader); // 0x1942D8
};
STATIC_ASSERT(EIStaticModel_size, sizeof(EIStaticModel) == 0x380);

// Wii: EIStaticSubModel, one piece of a static model. PS2 vtables 0x4B2230 and 0x4B21E8.
class EIStaticSubModel : public EInstance {
public:
    int mSubModelIndex;      // 0x80  Wii +0x78: which of the model's sub-models. Name ours
    InstanceData mData;      // 0x84  Wii +0x7C: GetInstanceData
    TArray<u32, TArrayDefaultAllocator> mShaderIndices; // 0x2a8  Wii +0x2A0. Name ours

    static ETypeInfo m_typeInfo; // 0x5B7F90

    EIStaticSubModel();                              // 0x17FE28
    void *operator new(unsigned int size);           // 0x194650
    void *operator new(unsigned int size, void *where); // 0x194690
    void operator delete(void *block) { MainHeap()->Free(block); }

    virtual void SafeDelete();                       // 0x1945B8
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x1945F0
    virtual const char *GetTypeName() const;         // 0x194600
    virtual u32 GetTypeKey() const;                  // 0x194610
    virtual u16 GetTypeVersion() const;              // 0x194620
    virtual ~EIStaticSubModel();                     // 0x1946B8
    virtual void Read(EStream &stream);              // 0x194778
    virtual void Write(EStream &stream);             // 0x17FF90
    virtual void Load(EFile &file);                  // 0x180088
    void DrawWithShadow(ELevelDrawData &data, EMat4 &mat, E3DWindow *window, f32 alpha); // 0x1802F8
    virtual int VisibilityTest(E3DWindow &window);   // 0x194988
    virtual void Draw(ELevelDrawData &data);         // 0x180548
    virtual void DrawWireFrame(ERC *erc);            // 0x1949B0
    virtual void RebuildShaders();                   // 0x194BA0
    virtual const char *GetInstName(InstType &type); // 0x194E88
    virtual void GetBoundSphere(EBoundSphere &sphere); // 0x194810
    virtual InstanceData *GetInstanceData();                // 0x194698
    virtual int GetSubModelId();                     // 0x1946A0
    virtual EIStaticSubModel *GetStaticSubModel();   // 0x1946A8
    virtual bool HasModifiableColor();               // 0x194B88
    virtual void ModifyColor(u32 color);             // 0x194B90
    virtual void RealizeShaderTuning();              // 0x194C40
    virtual u32 GetModifiableColor();                // 0x194B98

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                         // 0x194548
    static void Construct(EIStaticSubModel *object); // 0x194570
    static void Destruct(EIStaticSubModel *object);  // 0x194598

    void Deallocate();       // 0x194758  Wii's name
    void DeallocateModel();  // 0x194838  Wii's name
    // The same, inlined (SetupModel).
    void DeallocateModelInline()
    {
        if (mData.mModel) {
            mData.mModel->DelRef();
            mData.mModel = 0;
        }
        for (int i = 0; i < mData.mNumDigests; i++)
            mData.mDigests[i].mShader->DelRef();
        mData.mNumDigests = 0;
        MainHeap()->Free(mData.mDigests);
        mData.mDigests = 0;
        mData.mModifiableColor = 0;
    }
    void SetupModel();       // 0x1948D0  (the name list calls it DeallocateModel)
    // Wii's names. The two Draw functions send one shader's piece, or put it in the order table.
    void DrawBeforeLevel(ELevelDrawData &data, EOrderTableData &entry, const DigestGeomShaderPtr *digest,
                         bool sort);  // 0x180B78
    void DrawNormal(ELevelDrawData &data, EOrderTableData &entry, const DigestGeomShaderPtr *digest,
                    bool sort);       // 0x180CB8
    // The order table's callbacks: the usual one, the sky's, and one for a shader that turns its
    // piece to the camera.
    static void OrderTableCallback(ELevelDrawData &data, EOrderTableData *entry);     // 0x194AC8
    static void SkyOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry);  // 0x194A10
    static void FaceOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x1809C0
    void BuildDigests();     // 0x180148  Wii: what SetupModel and RebuildShaders call last
    // Wii: IsLevel, whether this piece of its owner's model has quad trees to cull by.
    bool IsLevel();          // 0x194C68
    // Wii's name: the shaders of this piece whose quad trees the window can see.
    void GetSubModelShaderIndexList(TArray<u32, TArrayDefaultAllocator> &list, E3DWindow *window); // 0x194CF8
    void GetSubModelShaderIndexList(TArray<u32, TArrayDefaultAllocator> &list,
                                    TArray<u32, TArrayDefaultAllocator> &other, E3DWindow *window,
                                    TArray<EVec3, TArrayDefaultAllocator> &points); // 0x194DB0
};
STATIC_ASSERT(EIStaticSubModel_size, sizeof(EIStaticSubModel) == 0x2b4);

#endif
