#ifndef ENGINE_RESOURCE_ERAMBIENTSCORE_H
#define ENGINE_RESOURCE_ERAMBIENTSCORE_H

#pragma interface

#include "game/level/EResource.h"
#include "common/eastl.h"

// Three floats with no constructors: ERAmbientSound's copy constructor moves each as a block,
// where EVec3's goes component by component. The name is ours.
struct ERSoundVec {
    f32 x, y, z;
};

// Wii: ERAmbientSound, one sound of a score; 0x34 bytes. Load reads the fields in order. The
// names are ours, from how AmbientSoundPlayer (game/simulator/core) uses them.
class ERAmbientSound {
public:
    // mPosition is one corner of the sound's box, with the least x and the greatest y and z.
    // mOtherCorner has the others (AmbientSoundPlayer::UpdateLoopingSoundPosition).
    ERSoundVec mPosition;   // 0x00
    ERSoundVec mOtherCorner;   // 0x0C
    u8 mVolume;             // 0x18  percent
    u8 mFlags;              // 0x19  1 looping, 2 only in a room
    u8 mPlacement;          // 0x1A  SetInitialSoundPosition switches on it
    u8 mProbability;        // 0x1B  percent, AddSoundBasedOnProbability
    u8 mDistance;           // 0x1C
    u8 mStartHour;          // 0x1D
    u8 mEndHour;            // 0x1E  before the start when the range runs past midnight
    u8 mDirection;          // 0x1F
    u8 mDirectionRange;     // 0x20
    u8 mSpeed;              // 0x21
    eastl::vector<u32, eastl::allocator> mSounds; // 0x24  one is picked at random

    ERAmbientSound() : mSounds(eastl::allocator())
    {
        mPosition.x = 0;
        mPosition.y = 0;
        mPosition.z = 0;
        mOtherCorner.x = 0;
        mOtherCorner.y = 0;
        mOtherCorner.z = 0;
        mVolume = 0;
        mFlags = 0;
        mPlacement = 0;
        mProbability = 0;
        mDistance = 0;
        mStartHour = 0;
        mEndHour = 0;
        mDirection = 0;
        mDirectionRange = 0;
        mSpeed = 0;
    }
    ERAmbientSound(const ERAmbientSound &other); // 0x44B430
    void Load(EFile *file); // 0x43C138
};

// Wii: ERAmbientScore, a resource. PS2 vtable 0x505820; its type-info object 0x5B9408 is named "ERAmbientScore" by
// the static initializer (0x3DF330 is called with the name string).
class ERAmbientScore : public EResource {
public:
    u32 field_0x14; // 0x14
    u32 field_0x18; // 0x18
    u32 field_0x1c; // 0x1C
    char *field_0x20; // 0x20  an array Load allocates and fills
    u32 field_0x24; // 0x24
    u8 field_0x28;  // 0x28
    u8 field_0x29;  // 0x29
    u8 mVolume;     // 0x2A  percent, AmbientSoundPlayer::UpdateSoundVolume. Name ours.
    eastl::vector<ERAmbientSound, eastl::allocator> mSounds; // 0x2C  New allocates 0x3C bytes

    static ETypeInfo m_typeInfo; // 0x5B9408

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERAmbientScore();                   // 0x43C438
    virtual void Refresh(EFile *file);           // 0x4505F0

    void Load(EFile *file, u32 a); // 0x43C548  Wii name and signature
    ERAmbientScore();                                   // 0x450588

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x450468
    static void Construct(ERAmbientScore *object);      // 0x4504A0
    static void Destruct(ERAmbientScore *object);       // 0x4504C0
};

#endif
