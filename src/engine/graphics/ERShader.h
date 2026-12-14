#ifndef ENGINE_GRAPHICS_ERSHADER_H
#define ENGINE_GRAPHICS_ERSHADER_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/EShaderManager.h"

class ERC;

// Wii: EShader, what a shader resource builds for the renderer. Only the slot Select calls is
// declared; its fields come before the vptr at +0x4C.
class EShader {
public:
    u8 pad_0x0[0x4c];

    virtual ~EShader();
    virtual void Select(ERC *erc, u32 a);

    // Wii: m_gLastShaderSet__7EShader. EGraphics::DeselectTextures clears it.
    static EShader *m_gLastShaderSet; // 0x50A6B8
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
    u8 pad_0x64[0x10]; // 0x64  New allocates 0x74 bytes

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
    bool SupportsMultiShaderStates() { return mKind == 2; }
    bool IsStateChangePending() { return (mFlags >> 2) & 1; }
    int SetShaderASyncForState(int state); // 0x455638
    u32 GetMultiShaderStateID(int state);  // 0x4555B8
    static void SetDefaultShaderState(int state); // 0x4554C0

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x44FE60
    void *operator new(unsigned int size, void *place); // 0x44FE90
    ERShader();                                         // 0x455318
    static EStorable *New();                            // 0x44FD58
    static void Construct(ERShader *object);            // 0x44FD80
    static void Destruct(ERShader *object);             // 0x44FDA8
};

#endif
