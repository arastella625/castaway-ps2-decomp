#include "engine/graphics/EInstance.h"
#include "base/core/EBoundTreeNode.h"
#include "base/core/EFile.h"
#include "base/core/EStream.h"
#include "common/EVec3Length.h"
#include "common/eastl.h"
#include "engine/graphics/ELights.h"
#include "game/EHouse.h"
#include "game/level/ELightGrid.h"
#include "game/level/ERLevel.h"
#include "game/level/ERLevelStream.h"
#include "game/level/LightColor.h"

// Wii: a function; inlined on PS2 (Load).
static inline EFile &operator>>(EFile &file, EBound3 &box)
{
    file.Read(&box.mMin, sizeof(EVec3));
    file.Read(&box.mMax, sizeof(EVec3));
    return file;
}

EStorable *EInstance::New()
{
    return new EInstance;
}

void EInstance::Construct(EInstance *object)
{
    new (object) EInstance;
}

void EInstance::Destruct(EInstance *object)
{
    object->EInstance::~EInstance();
}

void EInstance::SafeDelete()
{
    delete this;
}

const ETypeInfo *EInstance::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EInstance::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EInstance::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EInstance::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void EInstance::Init()
{
}

void EInstance::Update()
{
}

void EInstance::DoAnimation()
{
}

void EInstance::DoLightingCalculation()
{
}

int EInstance::VisibilityTest(E3DWindow &window)
{
    return 1;
}

void EInstance::Draw(ELevelDrawData &data)
{
}

void EInstance::DrawShadow(ELevelDrawData &data)
{
}

void EInstance::DrawWireFrame(ERC *erc)
{
}

void EInstance::SetOrient(const EMat4 &orient)
{
}

void EInstance::RebuildShaders()
{
}

int EInstance::GetUpdatePriority()
{
    return 50;
}

void EInstance::RegisterFloor()
{
}

void EInstance::GetShadowCenter(EVec3 &center) const
{
}

const EBound3 *EInstance::GetBounds() const
{
    return &mBounds;
}

void EInstance::ReadInstanceData(EStream &stream, bool b)
{
}

bool EInstance::CanReloadInstanceData()
{
    return false;
}

ERLevel *EInstance::GetLevel()
{
    return mLevel;
}

EInstance *EInstance::GetOwner()
{
    return this;
}

int EInstance::GetNumRoomID()
{
    return 0;
}

int EInstance::GetRoomID(u32 index)
{
    return 0;
}

int EInstance::GetInstanceFlags()
{
    return mInstanceFlags;
}

int EInstance::GetSubModelId()
{
    return 0;
}

EIStaticSubModel *EInstance::GetStaticSubModel()
{
    return 0;
}

void EInstance::GetVelocity(EVec3 &velocity)
{
    velocity.Set(0.0f);
}

void EInstance::GetPos(EVec3 &pos)
{
    pos.Set(0.0f);
}

void EInstance::GetOrient(EMat4 &orient)
{
    orient.Id();
}

bool EInstance::HasModifiableColor()
{
    return false;
}

void EInstance::ModifyColor(u32 color)
{
}

u32 EInstance::GetModifiableColor(u32 index)
{
    return 0;
}

void EInstance::AddedToLevel(ERLevel *level)
{
}

void EInstance::AboutToBeRemovedFromLevel(ERLevel *level)
{
}

void EInstance::RemovedFromLevel(ERLevel *level)
{
}

bool EInstance::HasInteractions()
{
    return false;
}

void EInstance::RealizeShaderTuning()
{
}

EInstance::EInstance()
{
    mBounds.mMin = mBounds.mMax = EVec3(0.0f);
    mLevel = 0;
    mUpdateNode = 0;
    field_0x7c = 0;
    field_0x20 = 0;
    mIsWall = 0;
    mInstanceFlags = 0xf;
    mBoundNode = 0;
    mInstanceID = 0;
    mFade = 1.0f;
    field_0x78 = 0;
    mPortalType = 0;
    mThisSideData = 0;
    mOtherSideData = 0;
    mOtherSideFn = 0;
    mThisSideFn = 0;
    mHiddenFn = 0;
    mHiddenData = 0;
    mIsShadow = 0;
    mShadowInterpolated = 0;
    mRoom = -1;
}

// Version 0 of the format has two more words, which nothing keeps.
void EInstance::Read(EStream &stream)
{
    switch (m_typeInfo.mNoName) {
    case 0: {
        u32 unused1, unused2;
        stream >> mInstanceID >> mLevel >> mBoundNode >> mInstanceFlags >> mBounds >> unused1 >> unused2;
        break;
    }
    case 1:
        stream >> mInstanceID >> mLevel >> mBoundNode >> mInstanceFlags >> mBounds;
        break;
    }
}

void EInstance::Load(EFile &file)
{
    switch (m_typeInfo.mNoName) {
    case 0: {
        u32 unused1, unused2;
        file >> mInstanceID >> mLevel >> mBoundNode >> mInstanceFlags >> mBounds >> unused1 >> unused2;
        break;
    }
    case 1:
        file >> mInstanceID >> mLevel >> mBoundNode >> mInstanceFlags >> mBounds;
        break;
    }
}

EInstance::~EInstance()
{
    RemoveFromLevel();
}

void EInstance::Write(EStream &stream)
{
    stream << mInstanceID << mLevel << mBoundNode << mInstanceFlags << mBounds;
}

void EInstance::SetBounds(const EBound3 &bounds)
{
    if (mLevel)
        mLevel->SetBounds(this, bounds);
    else
        mBounds = bounds;
}

void EInstance::GetBoundSphere(EBoundSphere &sphere)
{
    mBounds.CalcBoundSphere(sphere);
}

void EInstance::RemoveFromLevel()
{
    if (mLevel)
        mLevel->RemoveInstance(this);
}

void EInstance::InsertInOrderTable(EOrderTableData &data)
{
    mLevel->InsertInOrderTable(data);
}

// Wii's name. Lowers a light's direction, and never leaves it level.
static inline void TruncateLightDirection(EVec3 &dir)
{
    dir.z -= 0.8f;
    Normalize(dir);
    if (dir.z == 0.0f)
        dir.z = -0.2f;
}

void EInstance::ShadowDirAtPoint(const EVec3 &pos, EVec3 &dir, int room)
{
    dir = EVec3(0.0f);
    const ELightGrid::LightData *lights = mLevel->GetLightGrid()->mLights;
    const s16 *indices = mLevel->GetLightGrid()->GetLightsAtLocation(pos, room);
    for (int i = 0; i < 4; i++) {
        int index = indices[i];
        if (index == -1)
            break;
        const ELightGrid::LightData &light = lights[index];
        if (light.mPos.z >= 0.0f) {
            EVec3 offset = pos - light.mPos;
            f32 distance = offset.MagSq();
            if (distance > 0.0f)
                dir += offset * (CalcColorIntensity(light.mColor) * light.mFalloff / distance);
        }
    }
}

void EInstance::CalcShadowLight(EVec3 &dir, s16 room)
{
    if (room >= 0) {
        ELightGrid::RoomData &data = mLevel->GetLightGrid()->GetRoomData(room);
        int strongest = data.GetStrongestDirectionalLightIndex();
        if (strongest >= 0) {
            dir = data.mDirectional[strongest].mPos * data.mDirectional[strongest].mLight->GetIntensity();
        } else {
            EVec3 center = mBounds.Center();
            center.z = 0.0f;
            if (mShadowInterpolated)
                ShadowDirAtPointWeighted(center, dir, room);
            else
                ShadowDirAtPoint(center, dir, room);
        }
        TruncateLightDirection(dir);
    }
}

void EInstance::ShadowDirAtPointWeighted(const EVec3 &pos, EVec3 &dir, int room)
{
    dir = EVec3(0.0f);
    const ELightGrid::LightData *lights = mLevel->GetLightGrid()->mLights;
    ELightGrid::LightWeight weights[12];
    mLevel->GetLightGrid()->GetLightWeightsAtLocation(pos, room, weights);
    for (int i = 0; i < 12; i++) {
        int index = weights[i].mIndex;
        if (index == -1)
            break;
        const ELightGrid::LightData &light = lights[index];
        if (light.mPos.z >= 0.0f) {
            EVec3 offset = pos - light.mPos;
            f32 distance = offset.MagSq();
            if (distance > 0.0f)
                dir += offset * (weights[i].mWeight * CalcColorIntensity(light.mColor) * light.mFalloff / distance);
        }
    }
}

// The point lights become directional ones, weaker with the square of the distance. The Wii keeps
// them as points.
void EInstance::CalcLights(const EVec3 &pos, ELights &lights, bool, bool)
{
    ELightGrid::RoomData &outside = mLevel->GetLightGrid()->GetRoomData(0);
    if (outside.mAmbient.mLight)
        lights.mAmbient = outside.mAmbient.mColor;
    else
        lights.mAmbient = EVec3(0.0f);
    lights.mNumDirectional = 0;
    for (int i = 0; i < outside.mNumDirectional; i++) {
        const ELightGrid::LightData &from = outside.mDirectional[i];
        ELights::Directional &to = lights.mDirectional[i];
        to.mColor = from.mColor;
        to.mDirection = from.mPos;
        lights.mNumDirectional++;
    }
    mLevel->GetLightsAtLocation(pos, 0, lights);
    int count = lights.mNumDirectional;
    for (int i = 0; i < lights.mNumPoints && count < 4; i++) {
        EVec3 offset = pos - lights.mPoints[i].mPosition;
        f32 length = Mag(offset);
        f32 scale = 1000000.0f;
        if (length > 0.000001f)
            scale = 1.0f / length;
        offset *= scale;
        f32 strength = lights.mPoints[i].mFalloff * scale;
        if (strength > 1.0f)
            strength = 1.0f;
        lights.mDirectional[count].mDirection = offset;
        strength *= strength;
        lights.mDirectional[count++].mColor = lights.mPoints[i].mColor * strength;
    }
    lights.mNumDirectional = count;
    lights.mNumPoints = 0;
}
