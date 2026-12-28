#include "game/level/EIPointLight.h"
#include "game/level/EILightUtil.h"

#define EIPOINTLIGHT_BODY inline
#include "game/level/EIPointLightBodies.h"

// The Wii's names, by whether the light falls indoors.
extern f32 c_outerLarge[2];       // 0x4920C8
extern f32 c_outerRegular[2];     // 0x4920D0
extern f32 c_outerSmall[2];       // 0x4920D8
extern f32 c_intensityLarge[2];   // 0x4920E0
extern f32 c_intensityRegular[2]; // 0x4920E8
extern f32 c_intensitySmall[2];   // 0x4920F0
extern f32 _portalOffset;         // 0x4920F8

// Wii: members of EInstance, inlined on PS2.
static inline void RegisterThisSideFn(EInstance *instance, u32 data, EInstance::LocationFunc fn)
{
    instance->mThisSideData = data;
    instance->mThisSideFn = fn;
}

static inline void RegisterOtherSideFn(EInstance *instance, u32 data, EInstance::LocationFunc fn)
{
    instance->mOtherSideData = data;
    instance->mOtherSideFn = fn;
}

static inline void GetOtherSide(EInstance *instance, s16 &id, s16 &room)
{
    if (instance->mOtherSideFn) {
        instance->mOtherSideFn(instance->mOtherSideData, 0, id, room);
    } else {
        id = room = -1;
    }
}

EStorable *EIPortalPointLight::New()
{
    return new EIPortalPointLight;
}

void EIPortalPointLight::Construct(EIPortalPointLight *object)
{
    new (object) EIPortalPointLight;
}

void EIPortalPointLight::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIPortalPointLight::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIPortalPointLight::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIPortalPointLight::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIPortalPointLight::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EIPortalPointLight::EIPortalPointLight()
{
    mInstanceFlags |= 0x100000;
    mPortal = 0;
    SetPosition(EVec3(0.0f));
    mFalloffStart = 0.0f;
    mFalloffEnd = c_outerRegular[0];
    mHasFalloff = true;
    SetIntensity(c_intensityRegular[0]);
    mOtherSide = false;
    mEnabled = true;
    EIPortalPointLight::Setup();
}

void EIPortalPointLight::Read(EStream &stream)
{
    EILight::Read(stream);
    EVec3 pos;
    if (m_typeInfo.mNoName == 0)
        stream >> pos >> mFalloffStart >> mFalloffEnd >> mHasFalloff;
    SetPosition(pos);
}

void EIPortalPointLight::Write(EStream &stream)
{
    EILight::Write(stream);
    EVec3 pos;
    GetPosition(pos);
    stream << pos << mFalloffStart << mFalloffEnd << mHasFalloff;
}

int EIPortalPointLight::GetLightType()
{
    return 4;
}

bool EIPortalPointLight::IsPointLight()
{
    return true;
}

void EIPortalPointLight::SetPortal(EInstance *portal, bool otherSide)
{
    mPortal = portal;
    mOtherSide = otherSide;
    Update();
}

// On only while the portal's two sides are different rooms.
bool EIPortalPointLight::IsEnabled()
{
    s16 id, room, otherId, otherRoom;
    GetLocationId(id, room);
    GetOtherSide(this, otherId, otherRoom);
    return otherRoom != room && mEnabled;
}

void EIPortalPointLight::LightingParameters(EVec3 &dir, f32 &falloff, EVec3 &pos, EVec3 &color)
{
    falloff = mFalloffEnd * 0.25f;
    GetPosition(pos);
    dir = EVec3(0.0f);
    s16 id, room, otherId, otherRoom;
    GetLocationId(id, room);
    GetOtherSide(this, otherId, otherRoom);
    if (room != otherRoom)
        color = mColor * mIntensity;
    else
        color = EVec3(0.0f);
}

#ifdef NON_MATCHING
// 0x17DD38: 91 of 178 words differ, 165 match when aligned. Only the room's index differs: the
// game sets it to 1 and clears it with movz, and every spelling here (before or after a helper,
// as ?:, as a comparison, through a second local, set in both branches) becomes sltu or movn.
// Moves the light to its side of the portal, with the reach and strength for the opening's size.
void EIPortalPointLight::Update()
{
    if (mOtherSide) {
        RegisterThisSideFn(this, mPortal->mOtherSideData, mPortal->mOtherSideFn);
        RegisterOtherSideFn(this, mPortal->mThisSideData, mPortal->mThisSideFn);
    } else {
        RegisterThisSideFn(this, mPortal->mThisSideData, mPortal->mThisSideFn);
        RegisterOtherSideFn(this, mPortal->mOtherSideData, mPortal->mOtherSideFn);
    }
    EMat4 mat;
    mPortal->GetOrient(mat);
    EVec3 offset(0.0f, _portalOffset, 0.0f);
    if (mOtherSide)
        offset.y = -offset.y;
    EVec3 pos = mat * offset;
    s16 id, room;
    GetLocationId(id, room);
    int inside = 1;
    if (room == 0)
        inside = 0;
    switch (mPortal->mPortalType) {
    case 1:
        pos.z = 2.0f;
        mFalloffEnd = c_outerRegular[inside];
        SetIntensity(c_intensityRegular[inside]);
        break;
    case 2:
        pos.z = 2.5f;
        mFalloffEnd = c_outerSmall[inside];
        SetIntensity(c_intensitySmall[inside]);
        break;
    case 3:
        pos.z = 1.0f;
        mFalloffEnd = c_outerLarge[inside];
        SetIntensity(c_intensityLarge[inside]);
        break;
    }
    SetPosition(pos);
}
#endif
