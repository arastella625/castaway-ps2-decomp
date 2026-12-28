#ifndef GAME_LEVEL_EIDIRLIGHT_H
#define GAME_LEVEL_EIDIRLIGHT_H

#pragma interface

#include "game/level/EILight.h"

// Wii: EIDirLight, light from one direction. PS2 vtable 0x4B2B90, with EInstance's own second
// table. New allocates 0xBC.
class EIDirLight : public EILight {
public:
    EVec3 mDir; // 0xb0  Wii +0xA4: GetDir

    static ETypeInfo m_typeInfo; // 0x5B8008

    EIDirLight();                                    // 0x192B70
    virtual void SafeDelete();                       // 0x191D78
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x191DB0
    virtual const char *GetTypeName() const;         // 0x191DC0
    virtual u32 GetTypeKey() const;                  // 0x191DD0
    virtual u16 GetTypeVersion() const;              // 0x191DE0
    virtual void Read(EStream &stream);              // 0x192C08
    virtual void Write(EStream &stream);             // 0x192BC8
    virtual void LightingParameters(EVec3 &a, f32 &b, EVec3 &c, EVec3 &d); // 0x192C58
    virtual void Setup();                            // 0x192CE8
    virtual int GetLightType();                      // 0x191E10

    static EStorable *New();                   // 0x191CF8
    static void Construct(EIDirLight *object); // 0x191D20
    static void Destruct(EIDirLight *object);  // 0x191D40
    // Wii: a function; inlined on PS2 in the level's static initialisation.
    static ETypeInfo *RegisterType(u16 version)
    {
        return m_typeInfo.Register(New, (void (*)(void *))Construct, (void (*)(void *))Destruct, version,
                                   "EIDirLight", &EILight::m_typeInfo);
    }

    // Wii's names; inlined on PS2 (ISimsObjectModel::AnimateLights).
    const EVec3 &GetDir() const { return mDir; }
    void SetDir(const EVec3 &dir) { mDir = dir; }
};

// Wii: EIAmbLight, light from everywhere. PS2 vtable 0x4B2A00. New allocates 0xB0.
class EIAmbLight : public EILight {
public:
    static ETypeInfo m_typeInfo; // 0x5B7FE0

    virtual void SafeDelete();                       // 0x191F10
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x191F48
    virtual const char *GetTypeName() const;         // 0x191F58
    virtual u32 GetTypeKey() const;                  // 0x191F68
    virtual u16 GetTypeVersion() const;              // 0x191F78
    virtual void LightingParameters(EVec3 &a, f32 &b, EVec3 &c, EVec3 &d); // 0x192A10
    virtual void Setup();                            // 0x192AB0
    virtual int GetLightType();                      // 0x191FA8
    virtual void CalcLightOnPoint(const EVec3 &point, EVec3 &light); // 0x192960

    static EStorable *New();                   // 0x191E48
    static void Construct(EIAmbLight *object); // 0x191E98
    static void Destruct(EIAmbLight *object);  // 0x191ED8
    // Wii: a function; inlined on PS2 in the level's static initialisation.
    static ETypeInfo *RegisterType(u16 version)
    {
        return m_typeInfo.Register(New, (void (*)(void *))Construct, (void (*)(void *))Destruct, version,
                                   "EIAmbLight", &EILight::m_typeInfo);
    }
};

#endif
