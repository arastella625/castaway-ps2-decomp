#ifndef ENGINE_RESOURCE_REFFECTSEMITTER_H
#define ENGINE_RESOURCE_REFFECTSEMITTER_H

#pragma interface

#include "game/level/EResource.h"

// Wii: REffectsEmitter, a resource. PS2 vtable 0x504DB0; its type-info object 0x5B9660 is named "REffectsEmitter" by
// the static initializer (0x3DF330 is called with the name string).
class ERTexture;

// Stand-in for the emitter description; only the texture is known.
struct EffectsEmitterData {
    u8 pad_0x0[0xb8];
    u32 mTextureID; // 0xB8
};

class REffectsEmitter : public EResource {
public:
    EffectsEmitterData *mData; // 0x14
    void *mBlock;              // 0x18  the block read from the file
    ERTexture *mTexture;       // 0x1C
    u32 mFlags;                // 0x20  2: mData is a block of its own

    static ETypeInfo m_typeInfo; // 0x5B9660

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~REffectsEmitter();                  // 0x4568D0
    virtual void Refresh(EFile *file);           // 0x456AF8
    virtual void DelRefSubResources();           // 0x4569D0
    virtual void AddRefSubResources();           // 0x456A48
    virtual int TryIncrementSubResources();      // 0x456A98
    REffectsEmitter();                                  // 0x456870

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x456740
    static void Construct(REffectsEmitter *object);     // 0x456778
    static void Destruct(REffectsEmitter *object);      // 0x456798

    void Deallocate();                                  // 0x456950
    // Deallocate's body, which the functions after it inline on PS2 (the destructor calls it).
    void DeallocateInline();
    void Load(EFile *file);                             // 0x44A888  Wii name and signature
};

#endif
