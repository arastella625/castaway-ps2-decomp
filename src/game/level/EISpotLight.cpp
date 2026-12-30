#include "game/level/EISpotLight.h"
#include "game/level/EILightUtil.h"

extern "C" f32 acosf(f32 x);
extern "C" f32 cosf(f32 x);

// Wii: EVec3's operator[] and its dot product, operator*.
static inline f32 &At(EVec3 &v, int i)
{
    return (&v.x)[i];
}

static inline f32 Dot(const EVec3 &a, const EVec3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

EStorable *EISpotLight::New()
{
    return new EISpotLight;
}

void EISpotLight::Construct(EISpotLight *object)
{
    new (object) EISpotLight;
}

void EISpotLight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EISpotLight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EISpotLight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EISpotLight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EISpotLight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EISpotLight::EISpotLight()
{
    mDir.Set(0.0f, 0.0f, -1.0f);
    mPos = EVec3(0.0f);
    mFalloffStart = 10.0f;
    mFalloffEnd = 20.0f;
    mInnerAngle = 0.52359885f;
    mOuterAngle = 0.785398245f;
    mHasFalloff = true;
    EISpotLight::Setup();
}

void EISpotLight::Read(EStream &stream)
{
    EILight::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mDir >> mPos >> mFalloffStart >> mFalloffEnd >> mInnerAngle >> mOuterAngle >> mHasFalloff;
}

void EISpotLight::Write(EStream &stream)
{
    EILight::Write(stream);
    stream << mDir << mPos << mFalloffStart << mFalloffEnd << mInnerAngle << mOuterAngle << mHasFalloff;
}

// The falloff's box, cut at the light on the sides the cone doesn't reach.
void EISpotLight::Setup()
{
    EBound3 bounds(0.0f);
    if (mHasFalloff) {
        bounds.Compute(mPos, mFalloffEnd);
    } else {
        bounds.mMin = EVec3(-FLT_MAX);
        bounds.mMax = EVec3(FLT_MAX);
    }
    f32 right = 1.57079649f;
    for (int i = 0; i < 3; i++) {
        EVec3 axis(0.0f);
        At(axis, i) = 1.0f;
        if (acosf(Dot(axis, mDir)) >= mOuterAngle * 0.5f + right) {
            At(bounds.mMax, i) = At(mPos, i);
        } else {
            At(axis, i) = -1.0f;
            if (acosf(Dot(axis, mDir)) >= mOuterAngle * 0.5f + right)
                At(bounds.mMin, i) = At(mPos, i);
        }
    }
    SetBoundsInline(this, bounds);
    mInnerCos = cosf(mInnerAngle * 0.5f);
    mOuterCos = cosf(mOuterAngle * 0.5f);
}
