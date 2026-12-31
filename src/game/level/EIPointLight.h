#ifndef GAME_LEVEL_EIPOINTLIGHT_H
#define GAME_LEVEL_EIPOINTLIGHT_H

#pragma interface

#include "game/level/EILight.h"

// Wii: EIPointLight. PS2 vtable 0x4B2D18, with EInstance's own second table. New allocates 0xD4.
// The name list has this constructor's name at 0x193338, which is EIPointAmbLight's: the Wii's
// two classes have these sizes and fields.
class EIPointLight : public EILight {
public:
    EVec3 mPos;        // 0xb0  Wii +0xA4: GetPosition
    int mTileX;        // 0xbc  Wii +0xB0: SetPosition, the position's whole part. Name ours
    int mTileY;        // 0xc0
    int mRoomId;       // 0xc4  Wii +0xB8: GetRoomId, -1 for none
    f32 mFalloffStart; // 0xc8  Wii +0xBC. Name ours
    f32 mFalloffEnd;   // 0xcc  Wii +0xC0: GetFalloffEnd
    bool mHasFalloff;  // 0xd0  Wii +0xC4: Setup gives the light no bounds without it. Name ours

    static ETypeInfo m_typeInfo; // 0x5B8080

    EIPointLight();                                  // 0x193530
    virtual void SafeDelete();                       // 0x191C00
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x191C38
    virtual const char *GetTypeName() const;         // 0x191C48
    virtual u32 GetTypeKey() const;                  // 0x191C58
    virtual u16 GetTypeVersion() const;              // 0x191C68
    virtual void Read(EStream &stream);              // 0x193680
    virtual void Write(EStream &stream);             // 0x1935D0
    virtual void LightingParameters(EVec3 &a, f32 &b, EVec3 &c, EVec3 &d); // 0x17D638
    virtual void CalcFullIntensityLightOnPoint(const EVec3 &point, f32 &intensity); // 0x193730
    virtual void Setup();                            // 0x17D7D0
    virtual int GetLightType();                      // 0x191C98
    virtual void GetPosition(EVec3 &pos);            // 0x191CA0
    virtual f32 GetFalloffEnd();                     // 0x191CC0

    void SetPosition(const EVec3 &pos); // 0x193800
    int GetRoomId() const { return mRoomId; } // Wii's name; inlined on PS2
    // Wii's name; inlined on PS2 (ELightGrid::ConnectPortalLights).
    f32 GetLumina() const
    {
        f32 falloff = mFalloffEnd * 0.25f;
        return mIntensity * falloff * falloff;
    }

    static EStorable *New();                     // 0x191B80
    static void Construct(EIPointLight *object); // 0x191BA8
    static void Destruct(EIPointLight *object);  // 0x191BC8
    // Wii: a function; inlined on PS2 in the level's static initialisation.
    static ETypeInfo *RegisterType(u16 version)
    {
        return m_typeInfo.Register(New, (void (*)(void *))Construct, (void (*)(void *))Destruct, version,
                                   "EIPointLight", &EILight::m_typeInfo);
    }
};

// Wii: EIPortalPointLight, the light a door or window lets through. PS2 vtable 0x4B26B0. New
// allocates 0xDC.
class EIPortalPointLight : public EIPointLight {
public:
    bool mOtherSide;    // 0xd4  Wii +0xC5: SetPortal, which side of the portal it lights. Name ours
    EInstance *mPortal; // 0xd8  Wii +0xC8: SetPortal

    static ETypeInfo m_typeInfo; // 0x5B7F40

    EIPortalPointLight();                            // 0x17D8F8
    virtual void SafeDelete();                       // 0x192EF8
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x192F30
    virtual const char *GetTypeName() const;         // 0x192F40
    virtual u32 GetTypeKey() const;                  // 0x192F50
    virtual u16 GetTypeVersion() const;              // 0x192F60
    virtual void Read(EStream &stream);              // 0x17DAA0
    virtual void Write(EStream &stream);             // 0x193910
    virtual void Update();                           // 0x17DD38
    virtual void LightingParameters(EVec3 &a, f32 &b, EVec3 &c, EVec3 &d); // 0x1939D8
    virtual void Setup();                            // 0x17DBF0
    virtual int GetLightType();                      // 0x192F90
    virtual bool IsEnabled();                        // 0x193B20
    virtual bool IsPointLight();                     // 0x192F98

    void SetPortal(EInstance *portal, bool otherSide); // 0x1938E0

    static EStorable *New();                           // 0x192E78
    static void Construct(EIPortalPointLight *object); // 0x192EA0
    static void Destruct(EIPortalPointLight *object);  // 0x192EC0
    // Wii: a function; inlined on PS2 in the level's static initialisation.
    static ETypeInfo *RegisterType(u16 version)
    {
        return m_typeInfo.Register(New, (void (*)(void *))Construct, (void (*)(void *))Destruct, version,
                                   "EIPortalPointLight", &EILight::m_typeInfo);
    }
};

// Wii: EIPointAmbLight. PS2 vtable 0x4B2528. New allocates 0xC8.
class EIPointAmbLight : public EILight {
public:
    EVec3 mPos;        // 0xb0  Wii +0xA4
    f32 mFalloffStart; // 0xbc  Wii +0xB0. Names as in EIPointLight
    f32 mFalloffEnd;   // 0xc0  Wii +0xB4
    bool mHasFalloff;  // 0xc4  Wii +0xB8

    static ETypeInfo m_typeInfo; // 0x5B8058

    EIPointAmbLight();                               // 0x193338
    virtual void SafeDelete();                       // 0x193298
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x1932D0
    virtual const char *GetTypeName() const;         // 0x1932E0
    virtual u32 GetTypeKey() const;                  // 0x1932F0
    virtual u16 GetTypeVersion() const;              // 0x193300
    virtual void Read(EStream &stream);              // 0x193478
    virtual void Write(EStream &stream);             // 0x1933C8
    virtual void Setup();                            // 0x17D510

    static EStorable *New();                        // 0x193218
    static void Construct(EIPointAmbLight *object); // 0x193240
    static void Destruct(EIPointAmbLight *object);  // 0x193260
    // Wii: a function; inlined on PS2 in the level's static initialisation.
    static ETypeInfo *RegisterType(u16 version)
    {
        return m_typeInfo.Register(New, (void (*)(void *))Construct, (void (*)(void *))Destruct, version,
                                   "EIPointAmbLight", &EILight::m_typeInfo);
    }
};

#endif
