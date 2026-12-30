#include "engine/graphics/EInstance.h"
#include "base/core/EBoundTreeNode.h"
#include "base/core/EFile.h"
#include "base/core/EStream.h"
#include "common/eastl.h"
#include "game/EHouse.h"
#include "game/level/ERLevel.h"
#include "game/level/ERLevelStream.h"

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
