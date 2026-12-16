#ifndef ENGINE_RESOURCE_ERAMBIENTSCORE_H
#define ENGINE_RESOURCE_ERAMBIENTSCORE_H

#pragma interface

#include "game/level/EResource.h"
#include "common/eastl.h"

// Wii: ERAmbientSound, one sound of a score; 0x34 bytes. The fields are read in order by Load
// and have no known meaning yet.
class ERAmbientSound {
public:
    u32 field_0x0;  // 0x00
    u32 field_0x4;  // 0x04
    u32 field_0x8;  // 0x08
    u32 field_0xc;  // 0x0C
    u32 field_0x10; // 0x10
    u32 field_0x14; // 0x14
    u8 field_0x18;  // 0x18
    u8 field_0x19;  // 0x19
    u8 field_0x1a;  // 0x1A
    u8 field_0x1b;  // 0x1B
    u8 field_0x1c;  // 0x1C
    u8 field_0x1d;  // 0x1D
    u8 field_0x1e;  // 0x1E
    u8 field_0x1f;  // 0x1F
    u8 field_0x20;  // 0x20
    u8 field_0x21;  // 0x21
    eastl::vector<u32, eastl::allocator> field_0x24; // 0x24

    ERAmbientSound() : field_0x24(eastl::allocator())
    {
        field_0x0 = 0;
        field_0x4 = 0;
        field_0x8 = 0;
        field_0xc = 0;
        field_0x10 = 0;
        field_0x14 = 0;
        field_0x18 = 0;
        field_0x19 = 0;
        field_0x1a = 0;
        field_0x1b = 0;
        field_0x1c = 0;
        field_0x1d = 0;
        field_0x1e = 0;
        field_0x1f = 0;
        field_0x20 = 0;
        field_0x21 = 0;
    }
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
    u8 field_0x2a;  // 0x2A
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
