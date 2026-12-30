#ifndef GAME_LEVEL_EISPOTLIGHT_H
#define GAME_LEVEL_EISPOTLIGHT_H

#pragma interface

#include "game/level/EILight.h"

// Wii: EISpotLight. PS2 vtable 0x4B23A0, with EInstance's own second table. New allocates 0xE4.
// The angles are in radians; the names from mFalloffStart on are ours.
class EISpotLight : public EILight {
public:
    EVec3 mPos;        // 0xb0  Wii +0xA4
    EVec3 mDir;        // 0xbc  Wii +0xB0
    f32 mFalloffStart; // 0xc8  Wii +0xBC
    f32 mFalloffEnd;   // 0xcc  Wii +0xC0
    f32 mInnerAngle;   // 0xd0  Wii +0xC4: 30 degrees
    f32 mOuterAngle;   // 0xd4  Wii +0xC8: 45 degrees
    bool mHasFalloff;  // 0xd8  Wii +0xCC
    f32 mInnerCos;     // 0xdc  Wii +0xD0: Setup, the cosine of half the angle
    f32 mOuterCos;     // 0xe0  Wii +0xD4

    static ETypeInfo m_typeInfo; // 0x5B7F68

    EISpotLight();                                   // 0x193D08
    virtual void SafeDelete();                       // 0x193C68
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x193CA0
    virtual const char *GetTypeName() const;         // 0x193CB0
    virtual u32 GetTypeKey() const;                  // 0x193CC0
    virtual u16 GetTypeVersion() const;              // 0x193CD0
    virtual void Read(EStream &stream);              // 0x17E110
    virtual void Write(EStream &stream);             // 0x17E008
    virtual void Setup();                            // 0x17E208

    static EStorable *New();                    // 0x193BE8
    static void Construct(EISpotLight *object); // 0x193C10
    static void Destruct(EISpotLight *object);  // 0x193C30
    // Wii: a function; inlined on PS2 in the level's static initialisation.
    static ETypeInfo *RegisterType(u16 version)
    {
        return m_typeInfo.Register(New, (void (*)(void *))Construct, (void (*)(void *))Destruct, version,
                                   "EISpotLight", &EILight::m_typeInfo);
    }
};

#endif
