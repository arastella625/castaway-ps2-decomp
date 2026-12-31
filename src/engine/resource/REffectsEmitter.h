#ifndef ENGINE_RESOURCE_REFFECTSEMITTER_H
#define ENGINE_RESOURCE_REFFECTSEMITTER_H

#pragma interface

#include "common/EVec3.h"
#include "game/level/EResource.h"

// Wii: REffectsEmitter, a resource. PS2 vtable 0x504DB0; its type-info object 0x5B9660 is named "REffectsEmitter" by
// the static initializer (0x3DF330 is called with the name string).
class ERTexture;

// The emitter's description (Wii: Effects::FastParticleEmitterInitData). The fields are named from
// what FastParticleEmitter does with them; the names are ours.
struct EffectsEmitterData {
    f32 mLifetime;       // 0x00  0 or less: every particle at once (PreRollParticles)
    f32 mSpin;           // 0x04
    f32 mSize;           // 0x08
    f32 mSizeRandom;     // 0x0C
    f32 mRate;           // 0x10  the emitter's field_0x180
    f32 mDuration;       // 0x14  Update calls Stop at this age. Name ours
    f32 mSpeed;          // 0x18
    f32 mSpeedRandom;    // 0x1C
    f32 field_0x20;      // 0x20  how far from the middle they start
    f32 mRadiusRandom;   // 0x24
    f32 mTilt;           // 0x28  the angle above the ground they leave at
    f32 mTiltRandom;     // 0x2C
    f32 mStartRotationA; // 0x30
    f32 mStartRotationB; // 0x34
    f32 mRotation;       // 0x38  RotateEmitter's first angle, negated
    f32 mRotationRateA;  // 0x3C  a second
    f32 mRotationRateB;  // 0x40
    s16 mMaxParticles;   // 0x44  negative for no limit (Stop)
    s16 mMaxAlive;       // 0x46  the most at one time (UpdateBurst). Name ours
    u32 mFlags;          // 0x48  bit 12 (AllocateParticlePackets), bit 29 (DieOnLastFrame_Lifetime)
    int mFlags2;         // 0x4C  bit 31 turns the emitter (RotateEmitter)
    EVec3 mBoxSize;      // 0x50  they start in or on an ellipsoid or box of this size
    f32 field_0x5c;      // 0x5C
    s16 mBurstCount;     // 0x60  particles in a burst, plus up to mBurstRandom more
    s16 mBurstRandom;    // 0x62
    f32 field_0x64;      // 0x64
    f32 mAngle;          // 0x68
    f32 mArc;            // 0x6C  how much of the circle around the emitter they leave through
    EVec3 mOffset;       // 0x70  from the effect's position. Name ours
    f32 mAngleRandom;    // 0x7C
    EVec3 mColor;        // 0x80
    f32 mRateRandom;     // 0x8c  with bit 18, a burst's time is scaled by this plus up to 1. Name ours
    EVec3 mColorRandom;  // 0x90
    u32 field_0x9c;      // 0x9C
    f32 mCycleLength;    // 0xA0  seconds a texture cycle lasts
    f32 mCycleRate;      // 0xA4  cycles a second
    f32 field_0xa8;      // 0xA8
    f32 field_0xac;      // 0xAC
    f32 mInheritVelocity; // 0xB0  how much of the emitter's own speed they take
    s8 mOpaque;          // 0xB4  1 sets the colours' alpha bit
    u8 mAlphaReference;  // 0xB5
    u32 mTextureID;      // 0xB8
    f32 mDelay;          // 0xBC  seconds before it starts (Update)
    f32 field_0xc0;      // 0xC0
};

// Wii: FastParticleEmitterInitDataV1, how version 1 files have it. The first 0x5C bytes are the
// same; the names are the ones above.
struct EffectsEmitterDataV1 {
    u8 mSame[0x60];
    f32 field_0x5c;    // 0x60
    s16 mBurstCount;   // 0x64
    s16 mBurstRandom;  // 0x66
    f32 field_0x64;    // 0x68
    f32 field_0x68;    // 0x6C
    EVec3 mOffset;     // 0x70
    f32 field_0x6c;    // 0x7C
    EVec3 field_0x80;  // 0x80
    f32 field_0x7c;    // 0x8C
    EVec3 field_0x90;  // 0x90
    f32 mRateRandom;   // 0x9C
    u32 field_0x9c;    // 0xA0
    f32 field_0xb0;    // 0xA4
    u8 pad_0xa8[5];
    u8 field_0xb4;     // 0xAD
    u8 mAlphaReference;     // 0xAE
    f32 mCycleLength;  // 0xB0
    f32 mCycleRate;    // 0xB4
    f32 field_0xa8;    // 0xB8
    f32 field_0xac;    // 0xBC
    u32 mTextureID;    // 0xC0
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
    void OldLoad(EFile *file);                          // 0x44A600  Wii name and signature
};

#endif
