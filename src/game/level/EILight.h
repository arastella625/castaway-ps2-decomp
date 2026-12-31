#ifndef GAME_LEVEL_EILIGHT_H
#define GAME_LEVEL_EILIGHT_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "engine/graphics/EInstance.h"

extern bool m_haveLightsChanged; // 0x4920C0  Wii: EILight::m_haveLightsChanged

// Wii: EILight, a light the level owns. EHouse::CleanUpRoomLights calls the destructor in
// EStorable's slot. PS2 vtable 0x4B2EA0, with EInstance's own second table 0x4B3500.
class EILight : public EInstance {
public:
    bool field_0x80;       // 0x80  Wii +0x78
    bool field_0x84;       // 0x84  Wii +0x79
    EInstance *field_0x88; // 0x88  Wii +0x7C, streamed as an instance
    bool mEnabled;         // 0x8c  Wii +0x80: IsEnabled
    f32 mIntensity;        // 0x90
    EVec3 mColor;          // 0x94
    EVec3 mIntensityScale; // 0xa0  Wii +0x94: GetIntensityScale
    bool field_0xac;       // 0xac  Wii +0xA0. New allocates 0xB0 bytes

    static ETypeInfo m_typeInfo; // 0x5B7EF0

    EILight();                                       // 0x17C688
    virtual void SafeDelete();                       // 0x191A38
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x191A70
    virtual const char *GetTypeName() const;         // 0x191A80
    virtual u32 GetTypeKey() const;                  // 0x191A90
    virtual u16 GetTypeVersion() const;              // 0x191AA0
    virtual ~EILight();                              // 0x191988
    virtual void Read(EStream &stream);              // 0x17C828
    virtual void Write(EStream &stream);             // 0x17C730
    virtual void Init();                             // 0x192E20
    virtual void LightingParameters(EVec3 &a, f32 &b, EVec3 &c, EVec3 &d); // 0x191AD0
    virtual void CalcFullIntensityLightOnPoint(const EVec3 &point, f32 &intensity); // 0x191AD8
    virtual void Setup();                            // 0x191AE0
    virtual int GetLightType();                      // 0x191AE8
    virtual void GetPosition(EVec3 &pos);            // 0x191AF0
    virtual bool IsEnabled();                        // 0x191B28
    virtual f32 GetFalloffEnd();                     // 0x191B30

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                  // 0x1919B8
    static void Construct(EILight *object);   // 0x1919E0
    static void Destruct(EILight *object);    // 0x191A00

    // Wii's names; inlined on PS2.
    static bool HaveLightsChanged() { return m_haveLightsChanged; }
    static void SetHaveLightsChanged(bool changed) { m_haveLightsChanged = changed; }
    void SetIntensity(f32 intensity) { mIntensity = intensity; }
    void SetColor(const EVec3 &color) { mColor = color; }
    void SetIntensityScale(const EVec3 &scale) { mIntensityScale = scale; }
    void UseScaleIntensity(bool use) { field_0xac = use; }
    f32 GetIntensity() const { return mIntensity; }
    const EVec3 &GetColor() const { return mColor; }
    EVec3 GetIntensityScale() const { return mIntensityScale; }
};

#endif
