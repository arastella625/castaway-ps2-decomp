#ifndef ENGINE_GRAPHICS_ERSHADER_H
#define ENGINE_GRAPHICS_ERSHADER_H

#pragma interface

#include "base/core/TArray.h"
#include "game/level/EResource.h"
#include "engine/manager/EShaderManager.h"

class ERC;
class ERTexture;
class ETexture;
struct EShaderDef;

// Wii: EShader, what a shader resource builds for the renderer. Its fields come before the vptr
// at +0x4C; the constructor (0x409778) stores vtable 0x500978.
class EShader {
public:
    // What ERShader::Deallocate frees before the shader: our names.
    // ERShader::AddRefSubResources indexes it as an array of 0x38-byte entries, one for each
    // texture: a texture is wanted where field_0x0 is set. field_0x4 of the first entry lists
    // the extra textures in the same way.
    struct Buffers {
        u32 field_0x0;
        void **field_0x4; // 0x4
        void *field_0x8; // 0x8
        u8 pad_0xc[0x2];
        u8 mFlags;       // 0xE  bit 3 is the z test (EShader::ClearZTest). Name ours.
        u8 pad_0xf[0xd];
        u8 field_0x1c;   // 0x1C  set in the first entry when field_0x4 holds extra textures (GetTexture)
        u8 pad_0x1d[0x1b];
    };

    u8 mTextureCount;  // 0x00  as many as its resource has textures (ERShader::ChangeCurrentShader)
    u8 pad_0x1[0x3];
    // Bit 26 (0x4000000): the shader has extra textures (ERShader::AddRefSubResources). Name ours.
    int mProperties;   // 0x04  read with sra
    u8 pad_0x8[0x28];
    Buffers *mBuffers; // 0x30
    u8 pad_0x34[0x14];
    u8 mCurrentPass;   // 0x48  which extra texture GetTexture returns. Name ours.
    u8 pad_0x49[0x3];

    virtual ~EShader();
    virtual void Select(ERC *erc, u32 a);
    virtual void SelectForShadowMask(ERC *erc);
    virtual bool Create(EShaderDef &def); // Wii slot 3; EGraphics::CreateShader destroys the shader when it fails
    virtual void SetSurfaceProperty(u32 property);
    virtual void SetSortOffset(s16 offset);
    virtual void ClearSurfaceProperty(u32 property);
    virtual void SetTexture(ETexture *texture, int stage);
    virtual void SetMultiTexture(ETexture *texture, int stage);

    ETexture *GetTexture(int pass) const; // 0x409AA8
    void ClearZTest();                    // 0x409B50

    // Wii: m_gLastShaderSet__7EShader. EGraphics::DeselectTextures clears it.
    static EShader *m_gLastShaderSet; // 0x50A6B8
};

// Wii: EShaderDef, the first part of a shader file. With kind 2 the resource is only a list of
// other shaders, one for each state. The field names are ours.
struct EShaderDef {
    int mKind;       // 0x0
    int field_0x4;   // 0x4
    u8 mStateCount;  // 0x8
    u8 *mStates;     // 0xC
    u32 *mShaderIds; // 0x10

    EShaderDef()
    {
        mKind = -1;
        field_0x4 = 0;
        mStateCount = 0;
        mStates = 0;
        mShaderIds = 0;
    }
    ~EShaderDef() { Deallocate(); }
    void Deallocate(); // 0x44FD00
};

// What ERShader holds at 0x70 while it blends between two states: our name.
struct EShaderBlend {
    TArray<f32, TArrayDefaultAllocator> field_0x0;  // 0x0
    TArray<f32, TArrayDefaultAllocator> field_0xc;  // 0xC
    TArray<u8, TArrayDefaultAllocator> field_0x18;  // 0x18

    ~EShaderBlend() {}
};

// Wii: ERShader, a resource (IconItem::ReleaseShader drops one with EResource::DelRef).
// Only what the decompiled code uses is declared.
class ERShader : public EResource {
public:
    EShader *mShader;    // 0x14
    ERShader *mOriginal; // 0x18  the shader this one copies, when it has none of its own. Name ours.
    ERShader *mIncoming; // 0x1C  the shader of the state it is changing to. Name ours.
    TArray<ERTexture *, TArrayDefaultAllocator> mTextures; // 0x20
    TArray<u32, TArrayDefaultAllocator> mTextureIds;       // 0x2C
    u32 field_0x38;        // 0x38  how many are in the next two
    ERTexture **field_0x3c; // 0x3C  more textures, for a shader whose flag 0x4000000 is set
    u32 *field_0x40;       // 0x40  and their ids
    EShaderDef mDef;       // 0x44  kind 2 when it has several states (Wii's SupportsMultiShaderStates)
    u8 mState;             // 0x58  the state in use
    int field_0x5c;        // 0x5C
    int mFlags;            // 0x60  bit 1 with several states, bit 2 while a change is pending. Name ours.
    u32 mIncomingId;       // 0x64
    f32 mBlend;            // 0x68
    u8 mStateIndex;        // 0x6C  which of mDef's states
    u8 mLastStateIndex;    // 0x6D
    u8 field_0x6e;         // 0x6E
    u8 field_0x6f;         // 0x6F
    EShaderBlend *mBlendData; // 0x70  New allocates 0x74 bytes

    // PS2 vtable 0x505B70; the type-info object is named "ERShader" by its static initializer.
    static ETypeInfo m_typeInfo; // 0x5B9570

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERShader();                       // 0x4553F0
    virtual void Load(EFile &file);            // 0x446860
    virtual void Refresh(EFile *file);         // 0x455490
    virtual void DelRefSubResources();         // 0x445950
    virtual void AddRefSubResources();         // 0x445D00
    virtual int TryIncrementSubResources();    // 0x446090
    virtual void DetachClone();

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
    bool SupportsMultiShaderStates() { return mDef.mKind == 2; }
    bool IsStateChangePending() { return (mFlags >> 2) & 1; }
    int SetShaderASyncForState(int state); // 0x455638
    u32 GetMultiShaderStateID(int state);  // 0x4555B8
    static void SetDefaultShaderState(int state); // 0x4554C0
    bool SetCurrentShaderForState(u8 state);      // 0x4554D0
    void ChangeCurrentShader(ERShader *shader);   // 0x4473C8
    void Deallocate();                            // 0x445830
    void DeallocateIncomingShader();              // 0x445BE8
    void AddToUpdateList();                       // 0x447EE8
    void RemoveFromUpdateList();                  // 0x447FA0
    inline int FindState(u8 state);
    static u8 m_defaultState;                     // 0x4A4188  Wii: m_defaultShaderState

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x44FE60
    void *operator new(unsigned int size, void *place); // 0x44FE90
    void operator delete(void *block) { _shaderman.Free(block); }
    ERShader();                                         // 0x455318
    static EStorable *New();                            // 0x44FD58
    static void Construct(ERShader *object);            // 0x44FD80
    static void Destruct(ERShader *object);             // 0x44FDA8
};

#endif
