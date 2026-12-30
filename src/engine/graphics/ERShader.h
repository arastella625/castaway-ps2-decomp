#ifndef ENGINE_GRAPHICS_ERSHADER_H
#define ENGINE_GRAPHICS_ERSHADER_H

#pragma interface

#include "base/core/TArray.h"
#include "game/level/EResource.h"
#include "engine/manager/EShaderManager.h"
#include "engine/graphics/EMaterial.h"
#include "engine/graphics/EShaderRenderPassDef.h"

class EMutex;
class ERC;
class ERTexture;
class ETexture;
class EShader;

// A shader's place on the update list, 0x24 bytes (EShader::AddToUpdateList). Names ours.
struct EShaderUpdateNode {
    EShader *mShader;         // 0x00
    EVec2 mScroll[3];         // 0x04  how far each pass's texture has moved, -1 to 1
    EShaderUpdateNode *mPrev; // 0x1C
    EShaderUpdateNode *mNext; // 0x20

    EShaderUpdateNode()
    {
        mScroll[0] = EVec2(0.0f);
        mScroll[1] = EVec2(0.0f);
        mScroll[2] = EVec2(0.0f);
    }
    void *operator new(unsigned int size) { return _shaderman.Alloc(size, 8); }
    void operator delete(void *block) { _shaderman.Free(block); }
};

// Name ours.
struct EShaderUpdateList {
    EShaderUpdateNode *mHead; // 0x0
    EShaderUpdateNode *mTail; // 0x4

    void Add(EShaderUpdateNode *node)
    {
        node->mPrev = mTail;
        if (mTail)
            mTail->mNext = node;
        else
            mHead = node;
        node->mNext = 0;
        mTail = node;
    }
    void Remove(EShaderUpdateNode *node)
    {
        if (mHead == node)
            mHead = node->mNext;
        else
            node->mPrev->mNext = node->mNext;
        if (mTail == node)
            mTail = node->mPrev;
        else
            node->mNext->mPrev = node->mPrev;
    }
};

// Wii: EShaderDef, what EGraphics::CreateShader and EShader::Create take; an EShader keeps one
// at +0 (EShader::Clone passes it back to CreateShader). PS2 puts the material at 0x10, not the
// Wii's 0xC, because EMaterial is 16-aligned here, which makes the struct 0x40 bytes.
struct EShaderDef {
    u8 mTextureCount;  // 0x00  1 by default; as many as its resource has textures (ERShader::ChangeCurrentShader)
    s16 mSortOffset;   // 0x02  EShader::SetSortOffset (Wii lha)
    // Bit 26 (0x4000000): the shader has extra textures (ERShader::AddRefSubResources). Bit 31 or
    // bit 26 puts the shader on the update list (EShader::Create). Name ours.
    int mProperties;   // 0x04
    int field_0x8;     // 0x08  8 by default
    EMaterial mMaterial; // 0x10
    TArray<EShaderRenderPassDef, TArrayDefaultAllocator> mPasses; // 0x30  one pass by default

    // Wii: __ct__10EShaderDefFv, inlined into EShader's constructor on PS2.
    EShaderDef()
    {
        mProperties = 0;
        field_0x8 = 8;
        mTextureCount = 1;
        mSortOffset = 0;
        mPasses.SetSize(1, 0);
    }
};

// Wii: EShader, what a shader resource builds for the renderer. Its fields come before the vptr
// at +0x4C; the constructor (0x409778) stores vtable 0x500978 (15 slots, named from the Wii's).
class EShader {
public:
    EShaderDef mDef;   // 0x00
    u32 mMagic;        // 0x40  0x900DBEEF while alive, 0xDEADBEEF once destroyed. Name ours.
    EShaderUpdateNode *mUpdateNode; // 0x44  set while it is on the update list
    // Wii's Update steps the next two by time and sets mCurrentPass from the first pass's frame
    // table. Names ours.
    u8 mCurrentPass;   // 0x48  which extra texture GetTexture returns
    u8 mFrame;         // 0x49
    u16 mFrameTimer;   // 0x4A

    EShader(); // 0x409778
    // The destructor gives the block back to the shader manager.
    static void operator delete(void *block) { _shaderman.Free(block); }

    virtual ~EShader();                                // 0x409840
    virtual void Select(ERC *erc, u32 a);              // 0x403120  empty in the base
    virtual void SelectForShadowMask(ERC *erc);        // 0x409B00
    virtual bool Create(EShaderDef &def);              // 0x4098B0  EGraphics::CreateShader destroys the shader when it fails
    virtual void SetSurfaceProperty(u32 property);     // 0x403128
    virtual void SetSortOffset(s16 offset);            // 0x403138
    virtual void ClearSurfaceProperty(u32 property);   // 0x403140
    virtual void SetTexture(ETexture *texture, int pass);       // 0x403158
    virtual void SetMultiTexture(ETexture *texture, int index); // 0x403170
    virtual void Validate();                           // 0x3F8B70
    virtual void SetAlternateShader(EShader *shader);  // 0x403188  empty in the base
    virtual void SetAlphaTestThreshold(f32 threshold, int pass); // 0x4031A0
    virtual void UpdateMaterialCoefficients();         // 0x4031B8  empty in the base
    virtual void Update(f32 dt);                       // 0x3F8890
    virtual EShader *Clone();                          // 0x409978

    ETexture *GetTexture(int pass) const; // 0x409AA8
    void ClearZTest();                    // 0x409B50
    static void SetShadowAlpha(f32 alpha); // 0x409B30  Wii's name
    void AddToUpdateList();               // 0x3F8690
    void RemoveFromUpdateList();          // 0x3F87C0

    // Wii: m_gLastShaderSet__7EShader. EGraphics::DeselectTextures clears it.
    static EShader *m_gLastShaderSet; // 0x50A6B8
    static void UpdateAll(f32 seconds); // 0x4099E8  Wii's name
    static EShaderUpdateList m_updateList; // 0x581DB0
    static EMutex m_updateListMutex;       // 0x581DB8
};

// The multi-state part of ERShader (+0x44): with kind 2 the resource is only a list of other
// shaders, one for each state. The Wii keeps these as ERShader's own fields
// (DoLoadMultiShader); the struct and every name in it are ours. It was called EShaderDef here
// until round 13, which is the Wii's name for the struct above.
struct EShaderStateList {
    int mKind;       // 0x0
    f32 mBlendTime;  // 0x4  seconds a change of state takes; 0 changes at once
    u8 mStateCount;  // 0x8
    u8 *mStates;     // 0xC
    u32 *mShaderIds; // 0x10

    EShaderStateList()
    {
        mKind = -1;
        mBlendTime = 0.0f;
        mStateCount = 0;
        mStates = 0;
        mShaderIds = 0;
    }
    ~EShaderStateList() { Deallocate(); }
    // Name ours; ERShader::DoLoadMultiShader inlines it.
    void Allocate()
    {
        Deallocate();
        if (mStateCount) {
            mStates = (u8 *)_shaderman.Alloc(mStateCount, 8);
            mShaderIds = (u32 *)_shaderman.Alloc(mStateCount * sizeof(u32), 8);
        }
    }
    void Deallocate(); // 0x44FD00
};

// What ERShader holds at 0x70 while it blends between two states: our name.
struct EShaderBlend {
    TArray<f32, TArrayDefaultAllocator> field_0x0;  // 0x0
    TArray<f32, TArrayDefaultAllocator> field_0xc;  // 0xC
    TArray<u8, TArrayDefaultAllocator> field_0x18;  // 0x18
    EMaterial mMaterial;                            // 0x30

    EShaderBlend(int passes)
    {
        field_0x0.SetSize(passes, 0);
        field_0x18.SetSize(passes, 0);
        field_0xc.SetSize(passes, 0);
        for (int i = 0; i < passes; i++) {
            field_0x0[i] = 0.0f;
            field_0xc[i] = 0.0f;
            field_0x18[i] = 0;
        }
    }
    EShaderBlend(EShaderDef &def)
    {
        field_0x0.SetSize(def.mTextureCount, 0);
        field_0x18.SetSize(def.mTextureCount, 0);
        field_0xc.SetSize(def.mTextureCount, 0);
        for (int i = 0; i < def.mTextureCount; i++) {
            field_0x0[i] = def.mPasses[i].mAlphaTestThreshold;
            field_0x18[i] = def.mPasses[i].field_0x18;
            field_0xc[i] = def.mPasses[i].field_0x14;
        }
        mMaterial.field_0x10 = def.mMaterial.field_0x10;
        mMaterial.field_0x0 = def.mMaterial.field_0x0;
    }
    ~EShaderBlend() {}
    void *operator new(unsigned int size) { return _shaderman.Alloc(size, 0x10); }
};

class ERShader;

// A resource shader's place on ERShader's own update list, 0xC bytes. Names ours.
struct ERShaderUpdateNode {
    ERShader *mShader;         // 0x0
    ERShaderUpdateNode *mPrev; // 0x4
    ERShaderUpdateNode *mNext; // 0x8

    void *operator new(unsigned int size) { return _shaderman.Alloc(size, 8); }
    void operator delete(void *block) { _shaderman.Free(block); }
};

// Name ours.
struct ERShaderUpdateList {
    ERShaderUpdateNode *mHead; // 0x0
    ERShaderUpdateNode *mTail; // 0x4

    void Add(ERShaderUpdateNode *node)
    {
        node->mPrev = mTail;
        if (mTail)
            mTail->mNext = node;
        else
            mHead = node;
        node->mNext = 0;
        mTail = node;
    }
    void Remove(ERShaderUpdateNode *node)
    {
        if (mHead == node)
            mHead = node->mNext;
        else
            node->mPrev->mNext = node->mNext;
        if (mTail == node)
            mTail = node->mPrev;
        else
            node->mNext->mPrev = node->mPrev;
    }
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
    EShaderStateList mDef; // 0x44  kind 2 when it has several states (Wii's SupportsMultiShaderStates)
    u8 mState;             // 0x58  the state in use
    ERShaderUpdateNode *mUpdateNode; // 0x5C  set while it is on the update list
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
    // Starts, steps or ends a change of state.
    virtual void Update(f32 dt, int hour, int minute, int weather); // 0x448070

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
    void SelectForShadowMask(ERC *erc) { GetShader()->SelectForShadowMask(erc); }

    // Wii's names; the first two are inlined on PS2 (UI2D::AddEntry).
    bool SupportsMultiShaderStates() { return mDef.mKind == 2; }
    bool IsMultiShader() const;            // 0x44FEB8  mFlags bit 1
    ERShader *GetCurrentShader() 
    {
        if (IsMultiShader())
            return mOriginal;
        return 0;
    }
    bool IsStateChangePending() { return (mFlags >> 2) & 1; }
    int SetShaderASyncForState(int state); // 0x455638
    u32 GetMultiShaderStateID(int state);  // 0x4555B8
    static void SetDefaultShaderState(int state); // 0x4554C0
    static void UpdateAll(f32 seconds, int hour, int minute, int weather); // 0x4489C0  Wii's name
    bool SetCurrentShaderForState(u8 state);      // 0x4554D0
    void ChangeCurrentShader(ERShader *shader);   // 0x4473C8
    void Deallocate();                            // 0x445830
    void DoLoad(EFile &file, EShaderDef &def);    // 0x4474E8
    void DoLoadMultiShader(char *data, EShaderDef &def); // 0x446FD8
    char *CopyShedData(EShaderDef &def, char *data);     // 0x447C00  returns the byte after its own
    void DeallocateIncomingShader();              // 0x445BE8
    void AddToUpdateList();                       // 0x447EE8
    void RemoveFromUpdateList();                  // 0x447FA0
    inline int FindState(u8 state);
    inline int StartState(int state); // SetShaderASyncForState's body. Name ours.
    inline bool UseState(u8 state); // SetCurrentShaderForState's body. Name ours.
    void SetDayNightShaderToClosestTime(int hour, int minute); // 0x448E90
    bool HasCommonTexture(ERShader *a, ERShader *b);           // 0x4483E0
    // Puts texture in slot index of the shader (of the one it copies, for a copy) and lets the
    // old one go.
    void SwapTexture(ERTexture *texture, int index);           // 0x4491D8
    void ReplaceTexture(ERTexture *texture, int index);        // 0x448FE0
    // Whether a shader with a single state has extra textures. Name ours.
    bool HasExtraTextures()
    {
        if ((mFlags >> 1) & 1)
            return false;
        if (GetShader() && &GetShader()->mDef)
            return (GetShader()->mDef.mProperties >> 26) & 1;
        return false;
    }
    ERShader *Clone(u32 id);                      // 0x446960  Wii's name
    void InterpolateShaders(f32 dt);              // 0x455818  Wii's name
    void BlendCurrentShader(f32 t);               // 0x448630  Wii's name
    void UpdateTimeOfDayShader();                 // 0x448520  Wii's name
    void UpdateWeatherShader(int weather);        // 0x455730  Wii's name
    static void InitDayNightShaders(int hour, int minute);            // 0x448C40
    static ERShaderUpdateList s_updateList; // 0x5A8308
    static EMutex s_updateListMutex;        // 0x5A8310
    static u8 m_defaultState;                     // 0x4A4188  Wii: m_defaultShaderState

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x44FE60
    void *operator new(unsigned int size, void *place); // 0x44FE90
    void operator delete(void *block) { _shaderman.Free(block); }
    ERShader();                                         // 0x455318
    void CreateEShaderForTexture(ETexture *texture);    // 0x4465D8  Wii's name
    static EStorable *New();                            // 0x44FD58
    static void Construct(ERShader *object);            // 0x44FD80
    static void Destruct(ERShader *object);             // 0x44FDA8
};

extern u32 _shaderVersion;            // 0x4A4184  of the file DoLoad read last (Wii names, these three)
extern u32 *_localizationShaders;     // 0x4A417C
extern u32 _localizationShadersCount; // 0x4A4180

#endif
