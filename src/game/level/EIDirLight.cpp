#include "game/level/EIDirLight.h"
#include "game/level/EILightUtil.h"

EStorable *EIDirLight::New()
{
    return new EIDirLight;
}

void EIDirLight::Construct(EIDirLight *object)
{
    new (object) EIDirLight;
}

void EIDirLight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIDirLight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIDirLight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIDirLight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIDirLight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EIDirLight::EIDirLight()
{
    mDir.Set(0.0f, 0.0f, -1.0f);
}

void EIDirLight::Read(EStream &stream)
{
    EILight::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mDir;
}

void EIDirLight::Write(EStream &stream)
{
    EILight::Write(stream);
    stream << mDir;
}

int EIDirLight::GetLightType()
{
    return 2;
}

void EIDirLight::LightingParameters(EVec3 &dir, f32 &falloff, EVec3 &pos, EVec3 &color)
{
    dir = mDir;
    color = GetColor() * GetIntensity();
    falloff = 0.0f;
    pos = EVec3(0.0f);
}

#ifdef NON_MATCHING
// Matches in every word, but the rebuild can't confirm its two constants: in the game a jump
// table follows them.
void EIDirLight::Setup()
{
    EBound3 bounds(0.0f);
    bounds.mMin = EVec3(-FLT_MAX);
    bounds.mMax = EVec3(FLT_MAX);
    SetBounds(bounds);
}
#endif

EStorable *EIAmbLight::New()
{
    return new EIAmbLight;
}

void EIAmbLight::Construct(EIAmbLight *object)
{
    new (object) EIAmbLight;
}

void EIAmbLight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIAmbLight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIAmbLight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIAmbLight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIAmbLight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

int EIAmbLight::GetLightType()
{
    return 1;
}

void EIAmbLight::LightingParameters(EVec3 &dir, f32 &falloff, EVec3 &pos, EVec3 &color)
{
    dir = EVec3(0.0f);
    falloff = 0.0f;
    pos = EVec3(0.0f);
    color = GetColor() * GetIntensity();
}

#ifdef NON_MATCHING
// Matches in every word, but the rebuild can't confirm its two constants: in the game a jump
// table follows them.
void EIAmbLight::Setup()
{
    EBound3 bounds(0.0f);
    bounds.mMin = EVec3(-FLT_MAX);
    bounds.mMax = EVec3(FLT_MAX);
    SetBounds(bounds);
}
#endif

void EIAmbLight::CalcLightOnPoint(const EVec3 &point, EVec3 &light)
{
    light = EVec3(0.0f);
    if (IsEnabled())
        light = GetColor() * GetIntensity();
}
