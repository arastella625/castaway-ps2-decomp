#include "game/level/EIPointLight.h"
#include "common/EVec3Length.h"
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

// How bright the light is at a place, by the distance on the ground alone and never over 1. A light
// that is off counts as half on.
void EIPointLight::CalcFullIntensityLightOnPoint(const EVec3 &point, f32 &intensity)
{
    EVec3 offset = point - mPos;
    offset.z = 0.0f;
    f32 zero = offset.z;
    f32 distance = MagXY(offset);
    intensity = GetIntensity();
    if (intensity == zero)
        intensity = 0.5f;
    if (distance != 0.0f) {
        f32 scale = 1.0f;
        if (mHasFalloff) {
            scale = mFalloffEnd / (4.0f * distance);
            scale *= scale;
        }
        intensity = scale * intensity;
        if (intensity > 1.0f)
            intensity = 1.0f;
    }
}
