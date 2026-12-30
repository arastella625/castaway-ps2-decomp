#include "game/level/EIPointLight.h"
#include "game/level/EILightUtil.h"

#define EIPOINTLIGHT_BODY
#include "game/level/EIPointLightBodies.h"

EStorable *EIPointLight::New()
{
    return new EIPointLight;
}

void EIPointLight::Construct(EIPointLight *object)
{
    new (object) EIPointLight;
}

void EIPointLight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIPointLight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIPointLight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIPointLight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIPointLight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void EIPointLight::Read(EStream &stream)
{
    EILight::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mPos >> mFalloffStart >> mFalloffEnd >> mHasFalloff;
}

void EIPointLight::Write(EStream &stream)
{
    EILight::Write(stream);
    stream << mPos << mFalloffStart << mFalloffEnd << mHasFalloff;
}

int EIPointLight::GetLightType()
{
    return 3;
}

void EIPointLight::GetPosition(EVec3 &pos)
{
    pos = mPos;
}

f32 EIPointLight::GetFalloffEnd()
{
    return mFalloffEnd;
}

// The light on the scene from here: a quarter of the reach, the place and the colour.
void EIPointLight::LightingParameters(EVec3 &dir, f32 &falloff, EVec3 &pos, EVec3 &color)
{
    falloff = mFalloffEnd * 0.25f;
    GetPosition(pos);
    color = GetIntensity() * GetColor();
    EVec3 scale(GetIntensityScale());
    if ((scale.x != 0.0f || scale.y != 0.0f || scale.z != 0.0f)
        && (scale.x != 1.0f || scale.y != 1.0f || scale.z != 1.0f))
        color = EVec3(color.x * scale.x, color.y * scale.y, color.z * scale.z);
    dir = EVec3(0.0f);
}

EStorable *EIPointAmbLight::New()
{
    return new EIPointAmbLight;
}

void EIPointAmbLight::Construct(EIPointAmbLight *object)
{
    new (object) EIPointAmbLight;
}

void EIPointAmbLight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIPointAmbLight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIPointAmbLight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIPointAmbLight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIPointAmbLight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EIPointAmbLight::EIPointAmbLight()
{
    mPos = EVec3(0.0f);
    mFalloffStart = 10.0f;
    mFalloffEnd = 20.0f;
    mHasFalloff = true;
    EIPointAmbLight::Setup();
}

void EIPointAmbLight::Read(EStream &stream)
{
    EILight::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mPos >> mFalloffStart >> mFalloffEnd >> mHasFalloff;
}

void EIPointAmbLight::Write(EStream &stream)
{
    EILight::Write(stream);
    stream << mPos << mFalloffStart << mFalloffEnd << mHasFalloff;
}
