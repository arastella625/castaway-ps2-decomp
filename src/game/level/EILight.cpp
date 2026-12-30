#include "base/core/EStream.h"
#include "common/eastl.h"
#include "game/level/EILight.h"

EStream &operator<<(EStream &stream, EInstance *instance);  // 0x192FA0
EStream &operator>>(EStream &stream, EInstance *&instance); // 0x192FC0

// Wii: functions; inlined on PS2. A bool is a word here and a byte in the stream.
static inline EStream &operator<<(EStream &stream, const bool &value)
{
    u8 byte = value ? 1 : 0;
    stream.Write(&byte, 1);
    return stream;
}
static inline EStream &operator>>(EStream &stream, bool &value)
{
    u8 byte;
    stream.Read(&byte, 1);
    value = byte != 0;
    return stream;
}

EStorable *EILight::New()
{
    return new EILight;
}

void EILight::Construct(EILight *object)
{
    new (object) EILight;
}

void EILight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EILight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EILight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EILight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EILight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EILight::~EILight()
{
}

void EILight::LightingParameters(EVec3 &a, f32 &b, EVec3 &c, EVec3 &d)
{
}

void EILight::CalcFullIntensityLightOnPoint(const EVec3 &point, f32 &intensity)
{
}

void EILight::Setup()
{
}

int EILight::GetLightType()
{
    return 0;
}

void EILight::GetPosition(EVec3 &pos)
{
    pos = EVec3(0.0f);
}

bool EILight::IsEnabled()
{
    return mEnabled;
}

f32 EILight::GetFalloffEnd()
{
    return 0.0f;
}

EILight::EILight()
{
    mEnabled = true;
    field_0x80 = true;
    field_0x84 = false;
    mIntensity = 1.0f;
    mColor = EVec3(1.0f);
    field_0x88 = 0;
    mIntensityScale.x = 1.0f;
    mIntensityScale.y = 1.0f;
    mIntensityScale.z = 1.0f;
    field_0xac = true;
    mInstanceFlags |= 0x100000;
}

void EILight::Init()
{
    Setup();
}

void EILight::Read(EStream &stream)
{
    EInstance::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mEnabled >> field_0x80 >> field_0x84 >> mIntensity >> mColor >> field_0x88;
}

void EILight::Write(EStream &stream)
{
    EInstance::Write(stream);
    stream << mEnabled << field_0x80 << field_0x84 << mIntensity << mColor << field_0x88;
}
