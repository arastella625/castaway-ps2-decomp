#include "game/animation/WindTree.h"

#include "base/core/EQuat.h"
#include "common/EVec3Length.h"
#include "engine/effects/EffectsManager.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EACNodeState.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/resource/ERModel.h"
#include "game/ISimInstance.h"
#include "game/animation/SAnimator2.h"
#include "game/level/ELightGrid.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/ERLevel.h"
#include "weather/WeatherManager.h"

extern "C" int rand(); // 0x47DC18
extern "C" f32 atanf(f32 x);
extern "C" f32 cosf(f32 x);
extern "C" f32 fabsf(f32 x); // abs.s here, unlike CallFabsf

// The C library's sqrtf, called as a function: GCC's builtin would put a sqrt.s and a NaN test
// before the call, so the declaration has a name the compiler does not know.
f32 LibSqrtf(f32 x) __asm__("sqrtf");

// Wii: ANGLE_DTOR; the constant is one step above pi / 180, as in EMidLotInstance.cpp.
static inline f32 ANGLE_DTOR(f32 degrees)
{
    return degrees * (3.14159265f * (1.0f / 180.0f));
}

static const f32 kInversePi = 0.318309886f;
static const f32 kQuarterPi = 0.785398163f;
static const f32 kInverseTwoPi = 0.159154943f;
static const f32 kMaxAngularVelocity = 12566.3711f; // 4000 pi

// A macro in the original too: the upper limit is only loaded on the way that uses it, where an
// inline function's argument would be loaded before the test.
#define CLAMP(value, low, high) ((value) >= (low) ? ((value) <? (high)) : (low))

// Also the original's, tested the other way round (UpdateAngularAcceleration).
#define CLAMP_BELOW_FIRST(value, low, high) ((value) < (low) ? (low) : ((value) <? (high)))

static inline EVec3 Cross(const EVec3 &a, const EVec3 &b)
{
    return EVec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static inline f32 Dot(const EVec3 &a, const EVec3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline EQuat Conjugate(const EQuat &q)
{
    return EQuat(-q.x, -q.y, -q.z, q.w);
}

// First a, then b.
static inline EQuat Concat(const EQuat &a, const EQuat &b)
{
    return b * a;
}

// The two managers' GetManager as the node callbacks have it. The springs call the functions.
static inline TreeBranchManager *BranchManager()
{
    if (!TreeBranchManager::s_pTreeBranchManager)
        TreeBranchManager::s_pTreeBranchManager = new TreeBranchManager;
    return TreeBranchManager::s_pTreeBranchManager;
}

static inline TreeManager *TrunkManager()
{
    if (!TreeManager::s_pTreeManager)
        TreeManager::s_pTreeManager = new TreeManager;
    return TreeManager::s_pTreeManager;
}

static inline int NodeCount(EAnimController *controller)
{
    return controller->mNodeInfo ? controller->mNodeInfo->GetSize() : 0;
}

AngularSpring::~AngularSpring()
{
}

AngularSpring::AngularSpring(const EVec3 &direction, f32 mass, f32 girth, bool active)
    : mDirection(direction), mGirth(girth), mMass(mass), mTwistAngle(0.0f), mTwistVelocity(0.0f),
      mTwistAccel(0.0f), mActive(active), field_0x78(0.0f), mWindForce(0.0f), field_0x90(0.0f), field_0x94(0.0f)
{
    mLength = Mag(mDirection);
    Normalize(mDirection);
    Init();
}

void AngularSpring::Init()
{
    mAngle = 0.0f;
    mAngularVelocity = 0.0f;
    mAngularAccel = 0.0f;
    field_0x24 = EVec3(0.0f);
    mWindForce = EVec3(0.0f);
    mInertia = mMass * (mLength * mLength) * (1.0f / 3.0f);
    mInverseInertia = 1.0f / mInertia;
    Normalize(mDirection);
    InitRotationalAxis();
    InitPlaneNormal();
    CalculateConstants(1250.0f, 5.0f, 0.5f);
}

void AngularSpring::InitRotationalAxis()
{
    mRotationAxis = EVec3(-mDirection.y, mDirection.x, 0.0f);
    Normalize(mRotationAxis);
}

void AngularSpring::InitPlaneNormal()
{
    mPlaneNormal = Cross(mDirection, mRotationAxis);
    Normalize(mPlaneNormal);
}

void AngularSpring::Update(f32 dt)
{
    TreeBranchManager *manager = TreeBranchManager::GetManager();
    if (mActive) {
        if (field_0x78.z > -10.0f)
            field_0x78.z -= 0.1f;
        else
            mActive = false;
    }
    mWindForce = manager->mWindForceMultiplier * GetWeatherManager()->mWindSpeed * GetWeatherManager()->mWindDirection;
    u32 steps = 1;
    if (dt > 0.1f)
        dt = 0.1f;
    dt *= 0.22499996f;
    if (dt > 0.0075f) {
        u32 limit = GetWeatherManager()->mWindLevel > 1 ? GetWeatherManager()->mWindLevel : 1;
        limit *= limit;
        if (limit < 1)
            limit = 1;
        steps = (u32)(dt * 133.333344f);
        steps = steps > limit ? limit : steps;
        for (u32 i = 0; i < steps; i++) {
            f32 accel = mAngularAccel;
            f32 twist = mTwistAccel;
            UpdateAngle(0.0075f);
            UpdateAngularAcceleration(0.0075f);
            UpdateAngularVelocity(0.0075f, accel, twist);
        }
    } else {
        f32 accel = mAngularAccel;
        f32 twist = mTwistAccel;
        UpdateAngle(dt);
        UpdateAngularAcceleration(dt);
        UpdateAngularVelocity(dt, accel, twist);
    }
}

// Drag goes with the root of the speed when the branch turns hard, with its square when less, and
// with the speed itself otherwise.
void AngularSpring::UpdateAngularAcceleration(f32 dt)
{
    u32 level = GetWeatherManager()->mWindLevel;
    field_0x78.z += (Effects::Rand2f() * 2.0f - 1.0f) * (f32)level;
    field_0x78.z = CLAMP_BELOW_FIRST(field_0x78.z, -10.0f - (f32)level, (f32)level + -10.0f);
    UpdateExternalTorque();
    if (mAngularAccel > 628.31854f) {
        f32 root1 = fastsqrtf(fabsf(mAngularVelocity));
        f32 spin1 = dt * 0.5f * mAngularAccel;
        mAngularAccel = mInverseInertia * (field_0x90 - mStiffness * mAngle - mDamping * 4.0f * (mAngularVelocity < 0.0f ? spin1 - root1 : root1 + spin1));
        f32 root2 = fastsqrtf(fabsf(mTwistVelocity));
        f32 spin2 = dt * 0.5f * mTwistAccel;
        mTwistAccel = mInverseInertia * (field_0x94 - mStiffness * (mTwistAngle * 4.0f) - mDamping * 4.0f * (mTwistVelocity < 0.0f ? spin2 - root2 : root2 + spin2));
    } else if (mAngularAccel > 3.1415927f) {
        f32 spin1 = dt * 0.5f * mAngularAccel;
        mAngularAccel = mInverseInertia * (field_0x90 - mStiffness * mAngle - mDamping * ((mAngularVelocity < 0.0f ? mAngularVelocity * -mAngularVelocity : mAngularVelocity * mAngularVelocity) + spin1));
        f32 spin2 = dt * 0.5f * mTwistAccel;
        mTwistAccel = mInverseInertia * (field_0x94 - mStiffness * (mTwistAngle * 4.0f) - mDamping * ((mTwistVelocity < 0.0f ? mTwistVelocity * -mTwistVelocity : mTwistVelocity * mTwistVelocity) + spin2));
    } else {
        mAngularAccel = mInverseInertia * (field_0x90 - mStiffness * mAngle
            - mDamping * (mAngularVelocity + dt * (mAngularAccel * 0.5f)));
        mTwistAccel = mInverseInertia * (field_0x94 - mStiffness * (mTwistAngle * 4.0f)
            - mDamping * (mTwistVelocity + dt * (mTwistAccel * 0.5f)));
    }
    mAngularAccel = CLAMP(mAngularAccel, -12566.3711f, 12566.3711f);
    mTwistAccel = CLAMP(mTwistAccel, -12566.3711f, 12566.3711f);
}

void AngularSpring::UpdateExternalTorque()
{
    EVec3 force = field_0x78 + mWindForce;
    ComputeCurrentBranchOrient();
    EVec3 torque = Cross(mCurrentOrient, force);
    field_0x90 = Dot(torque, mRotationAxis) * mLength;
    field_0x94 = torque.z;
}

void AngularSpring::ComputeCurrentBranchOrient()
{
    EQuat branch(mDirection.x, mDirection.y, mDirection.z, 0.0f);
    EQuat turn(mRotationAxis, -mAngle);
    EQuat result = Concat(Concat(turn, branch), Conjugate(turn));
    mCurrentOrient = EVec3(result.x, result.y, result.z);
    Normalize(mCurrentOrient);
}

// The torsion a round bar gives: modulus and area over length squared, and the damping that
// follows from the natural frequency.
void AngularSpring::CalculateConstants(f32 modulus, f32 scale, f32 damping)
{
    mModulus = modulus;
    f32 radius = mGirth * kInversePi;
    f32 area = radius * radius * kQuarterPi;
    mStiffness = scale * modulus * area / (mLength * mLength);
    f32 frequency = LibSqrtf(mStiffness / mMass) * kInverseTwoPi;
    mDamping = 2.0f * damping * frequency;
}

void AngularSpring::UpdateAngle(f32 dt)
{
    mAngle += dt * mAngularVelocity + dt * (dt * 0.5f) * mAngularAccel;
    mTwistAngle += dt * mTwistVelocity + dt * (dt * 0.5f) * mTwistAccel;
}

void AngularSpring::UpdateAngularVelocity(f32 dt, f32 accel, f32 twistAccel)
{
    mAngularVelocity += dt * ((accel + mAngularAccel) * 0.5f);
    mTwistVelocity += dt * ((twistAccel + mTwistAccel) * 0.5f);
    mAngularVelocity = CLAMP(mAngularVelocity, -kMaxAngularVelocity, kMaxAngularVelocity);
    mTwistVelocity = CLAMP(mTwistVelocity, -kMaxAngularVelocity, kMaxAngularVelocity);
}

LinearSpring2D::~LinearSpring2D()
{
}

void LinearSpring2D::Init()
{
    f32 radius = mGirth * kInversePi;
    mInverseMass = 1.0f / mMass;
    mArea = radius * radius * kQuarterPi;
    mForce = EVec3(0.0f);
    CalculateConstants(100000.0f, 100.0f, 90.0f);
}

void LinearSpring2D::CalculateConstants(f32 modulus, f32 scale, f32 damping)
{
    mModulus = modulus;
    mStiffness = scale * modulus * mArea / (mLength * mLength * mLength);
    f32 frequency = LibSqrtf(mStiffness / mMass) * kInverseTwoPi;
    mDamping = 2.0f * damping * frequency;
}

void LinearSpring2D::UpdatePosition(f32 dt)
{
    mPosition += dt * mVelocity + dt * (dt * 0.5f) * mAccel;
}

void LinearSpring2D::UpdateVelocity(f32 dt, EVec3 &accel)
{
    mVelocity += 0.5f * dt * (accel + mAccel);
}

void LinearSpring2D::Update(f32 dt)
{
    u32 steps = 1;
    TreeManager *manager = TreeManager::GetManager();
    mForce = manager->mWindForceMultiplier * GetWeatherManager()->mWindSpeed * GetWeatherManager()->mWindDirection;
    if (dt > 0.005f) {
        u32 limit = GetWeatherManager()->mWindLevel > 1 ? GetWeatherManager()->mWindLevel : 1;
        limit *= limit;
        if (limit < 20)
            limit = 20;
        steps = (u32)(dt * 200.0f);
        steps = steps > limit ? limit : steps;
        for (u32 i = 0; i < steps; i++) {
            EVec3 accel(mAccel);
            UpdatePosition(0.005f);
            UpdateAcceleration(0.005f);
            UpdateVelocity(0.005f, accel);
        }
    } else {
        EVec3 accel(mAccel);
        UpdatePosition(dt);
        UpdateAcceleration(dt);
        UpdateVelocity(dt, accel);
    }
}

void LinearSpring2D::UpdateAcceleration(f32 dt)
{
    mAccel = mInverseMass * (mForce - mStiffness * mPosition - mDamping * (mVelocity + dt * 0.5f * mAccel));
}

// Leans the trunk about the axis it sways on; the offset it works out is thrown away.
void LinearSpring2D::ComputeTipRotationTranslation(f32 height, f32 full, EQuat &rotation, EVec3 &offset, f32 scale)
{
    f32 inverse = 1.0f / (full * full);
    f32 ratio = inverse * inverse * (height * height * height);
    ratio = CLAMP(ratio, 0.0f, 4.0f);
    offset = ratio * mPosition;
    offset *= -1.0f;
    f32 rise = Mag(offset) * 3.0f;
    f32 run = mLength * height;
    f32 angle = scale * atanf(rise / run);
    EVec3 axis = ComputeRotationAxis();
    if (CallFabsf(Mag(axis) - 1.0f) < 0.001f)
        rotation = EQuat(axis, angle);
    offset = EVec3(0.0f);
}

EVec3 LinearSpring2D::ComputeRotationAxis()
{
    EVec3 sway(mPosition.x, mPosition.y, 0.0f);
    EVec3 axis(-sway.y, sway.x, 0.0f);
    if (axis.x * sway.y - axis.y * sway.x < 0.0f)
        axis *= -1.0f;
    if (axis.MagSq() < 1e-10f * 1e-10f)
        axis *= 1e20f;
    Normalize(axis);
    return axis;
}

TreeBranchManager *TreeBranchManager::GetManager()
{
    if (!s_pTreeBranchManager)
        s_pTreeBranchManager = new TreeBranchManager;
    return s_pTreeBranchManager;
}

TreeBranchManager::TreeBranchManager()
{
    mLevel = 0;
    Init();
}

// Makes a spring for every direction, and for every direction two branches, one per controller.
void TreeBranchManager::Init()
{
    mWindForceMultiplier = 10.0f;
    field_0x20fc = 2.0f;
    ComputeMidLotData();
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++)
            mTreeInfo[i][j].Init();
    }
    for (u32 i = 0; i < 36; i++) {
        EVec3 direction = GetBranchDirection((WindTree::eBranchOrientation)i);
        mSprings[i] = CreateAngularSpring(direction, 10.0f, 1.0f, true);
    }
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++) {
            mBranches[i][j] = new BranchInstance((MidLotObject *)&mMidLotData[i][j]);
            mBranches[i][j]->Init();
            mBranches[i][j]->mOrientation = j;
            EVec3 rotation = GetBranchCompositeEulerRotation((WindTree::eBranchOrientation)j);
            mBranches[i][j]->UpdateDrawRotation(rotation);
        }
    }
    InitAddtionalPalmBranchInstances();
}

// The models of the other two palms' branches, which borrow the animation of the first.
void TreeBranchManager::InitAddtionalPalmBranchInstances()
{
    for (u32 i = 1; i < 3; i++) {
        u32 id = GetPalmBranchModelID((WindTree::ePalmBranchType)i);
        if (id) {
            mInstanceData[i - 1].mModel = (ERModel *)_modelman.AddRef(id, 0, 0);
            if (!mInstanceData[i - 1].mModel)
                return;
            BuildBranchDigests(i - 1);
        }
        if (mInstanceData[i - 1].mModel->HasModifiableColor())
            mInstanceData[i - 1].mModifiableColor = 0;
    }
}

// As EIStaticModel::BuildDigests, without the shaders' flags.
void TreeBranchManager::BuildBranchDigests(u32 controller)
{
    if (!mInstanceData[controller].mModel)
        return;
    mInstanceData[controller].mNumDigests = mInstanceData[controller].mModel->GetShaderCount();
    if (mInstanceData[controller].mNumDigests) {
        mInstanceData[controller].mDigests = (DigestGeomShaderPtr *)MainHeap()->MallocWrapper(
            mInstanceData[controller].mNumDigests * sizeof(DigestGeomShaderPtr), 0);
        DigestGeomShaderPtr *digest = mInstanceData[controller].mDigests;
        for (int i = 0; i < mInstanceData[controller].mModel->mSubModels.GetCount(); i++) {
            ESubModel &sub = mInstanceData[controller].mModel->mSubModels[i];
            for (int j = 0; j < sub.mShaders.GetCount(); j++) {
                ESubModelShader &shader = sub.mShaders[j];
                shader.field_0x20 = (EResource *)&sub;
                digest->mShader = (ERShader *)_shaderman.AddRef(shader.mShaderId, 0, 0);
                digest->mSortKey = sub.field_0xc;
                digest->field_0x2 = 0;
                digest->mDL = shader.mDL;
                digest++;
            }
        }
    }
}

void TreeBranchManager::ComputeMidLotData()
{
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++) {
            BranchMidLotData &data = mMidLotData[i][j];
            data.mAnimID = 0xe237ea89;
            data.mCharacterID = GetBranchCharID((WindTree::eBranchAnimControllers)i);
            data.mModelID = GetBranchModelID((WindTree::eBranchAnimControllers)i);
            data.mScale = EVec3(1.0f, 1.0f, 1.0f);
            data.mPosition = EVec3(0.0f);
            data.field_0x30 = 0;
            data.field_0x38 = 0;
            data.field_0x34 = 0;
            data.mRotation = GetBranchCompositeEulerRotation((WindTree::eBranchOrientation)j);
        }
    }
}

u32 TreeBranchManager::GetBranchCharID(WindTree::eBranchAnimControllers controller)
{
    switch (controller) {
    case WindTree::BRANCH_CONTROLLER_0:
        return 0x711cce9f;
    case WindTree::BRANCH_CONTROLLER_1:
        return 0xbc76bfd5;
    }
    return 0x711cce9f;
}

u32 TreeBranchManager::GetBranchModelID(WindTree::eBranchAnimControllers controller)
{
    switch (controller) {
    case WindTree::BRANCH_CONTROLLER_0:
        return 0x711cce9f;
    case WindTree::BRANCH_CONTROLLER_1:
        return 0xbc76bfd5;
    }
    return 0x711cce9f;
}

AngularSpring *TreeBranchManager::CreateAngularSpring(EVec3 &direction, f32 mass, f32 girth, bool active)
{
    return new AngularSpring(direction, mass, girth, active);
}

#ifdef NON_MATCHING
// The way a branch points at rest: along x, turned by its angles.
// 53 of 70 words differ, and all 51 match with -ffast-math: the game drops the vector's two zeros
// from the product, which this GCC only does with that flag.
EVec3 TreeBranchManager::GetBranchDirection(WindTree::eBranchOrientation orientation)
{
    EVec3 rotation = GetBranchCompositeEulerRotation(orientation);
    EQuat turn;
    turn.SetEuler(rotation.x, rotation.y, rotation.z);
    EMat4 mat;
    turn.ToMat4(mat);
    EVec3 direction(1.0f, 0.0f, 0.0f);
    direction = direction * mat;
    return direction;
}
#endif

// Three branches to a direction, one every 30 degrees; the outer two lean 30 degrees each way.
EVec3 TreeBranchManager::GetBranchCompositeEulerRotation(WindTree::eBranchOrientation orientation)
{
    u32 step = (u32)orientation / 3;
    int side = (u32)orientation % 3;
    f32 turn = ANGLE_DTOR((f32)(step * 30));
    f32 lean = 0.0f;
    switch (side) {
    case 0:
        lean = ANGLE_DTOR(-30.0f);
        break;
    case 1:
        break;
    case 2:
        lean = ANGLE_DTOR(30.0f);
        break;
    }
    EMat4 matrix;
    matrix.RotateY(lean);
    matrix.PostRotateZ(turn);
    EVec3 rotation = matrix.ToEulerXYZ();
    return rotation;
}

AngularSpring *TreeBranchManager::GetBranchSpring(WindTree::eBranchOrientation orientation)
{
    return mSprings[orientation];
}

EVec3 &TreeBranchManager::GetLastPosition(u32 style, u32 orientation)
{
    return mLastPositions[GetBranchControllerForStyle((WindTree::eBranchStyle)style)][orientation];
}

void TreeBranchManager::SetLastPosition(const EVec3 &position, u32 style, u32 orientation)
{
    mLastPositions[GetBranchControllerForStyle((WindTree::eBranchStyle)style)][orientation] = position;
}

void TreeBranchManager::SetLevel(ERLevel *level)
{
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++)
            mBranches[i][j]->SetLevel(level);
    }
    mLevel = level;
}

// Moves every branch of both styles one frame (EMidLotInstance slot 11).
void TreeBranchManager::DoAnimation()
{
    for (u32 style = 0; style < 2; style++)
        for (u32 i = 0; i < 36; i++)
            mBranches[style][i]->DoAnimation();
}

// Lights both styles' branches from the ground outside: its directional lights, then the point
// lights near the first branch as directional ones, up to four in all. EInstance::CalcLights does
// the same for an object.
void TreeBranchManager::DoLightingCalculations(u32 controller)
{
    ELights &lights = mInstanceData[controller].mLights;
    EVec3 pos(mInstanceData[controller].mBoundSphere.mCenter);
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

// Wii: ComputeSpringTipAngle, a function there. How far the tip of the trunk's chain turns when
// its base turns by `angle`.
static inline f32 ComputeSpringTipAngle(f32 angle)
{
    f32 bend = cosf(angle);
    f32 tip = fabsf(ANGLE_DTOR(180.0f) - acosf((1.0f - 2.0f * bend) / LibSqrtf(5.0f - 4.0f * cosf(angle))));
    if (angle < 0.0f)
        tip = -tip;
    return tip;
}

// Wii: AngularSpring::ComputeTipRotationTranslation, a function there.
static inline void ComputeTipRotationTranslation(AngularSpring *spring, EQuat &rotation, EVec3 &offset, f32 scale)
{
    f32 bend = scale * ComputeSpringTipAngle(spring->mAngle);
    f32 twist = scale * ComputeSpringTipAngle(spring->mTwistAngle);
    rotation.Set(-twist, -bend, twist);
}

void TreeBranchManager::AnimateBranch(u32 id, EACTrack *track, const EMat4 &mat, ERCharacter *character, EACNodeState *nodes)
{
    if (!id || !track)
        return;
    BranchInstance *branch = (BranchInstance *)id;
    AngularSpring *spring = BranchManager()->GetBranchSpring((WindTree::eBranchOrientation)branch->mOrientation);
    u32 count = NodeCount(branch->mAnim.Controller());
    for (u32 i = 2; i < count; i++) {
        EACNodeState state;
        ComputeTipRotationTranslation(spring, state.mRotation, state.mPosition, 2.0f / (f32)(count - 1));
        state.mPosition = EVec3(0.0f);
        state.mScale = EVec3(1.0f);
        state.mFlags |= 1;
        EAnimController::Layer(1.0f, nodes[i], state);
    }
}

// Wii: EBaseInstance::SetInstAlpha, inlined on PS2.
static inline void SetInstAlpha(EBaseInstance *instance, f32 alpha)
{
    if (alpha < 0.0f)
        alpha = 0.0f;
    else if (alpha > 1.0f)
        alpha = 1.0f;
    instance->mFade = alpha;
}

// Draws the shared branches once for every tree that uses them, moved to its tip: first the trees of
// the lot's surroundings, then the objects. Styles 1 and 3 are the other two palms.
void TreeBranchManager::Draw(ERC *rc)
{
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (!window)
        return;
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++) {
            BranchInstance *branch = mBranches[i][j];
            {
                eastl::list<TreeInstance *, eastl::allocator>::iterator it;
                eastl::list<TreeInstance *, eastl::allocator>::iterator first;
                eastl::list<TreeInstance *, eastl::allocator>::iterator last;
                first = mTreeInfo[i][j].GetMopList().begin();
                last = mTreeInfo[i][j].GetMopList().end();
                for (it = first; it != last; ++it) {
                    TreeInstance *tree = *it;
                    EVec3 pos = tree->GetTreeTipPos();
                    EVec3 offset = pos - mLastPositions[i][j];
                    branch->UpdateDrawPosition(offset);
                    mLastPositions[i][j] = pos;
                    if ((branch->VisibilityTest(*window) & 1) == 0) {
                        SetInstAlpha(branch, tree->mFade);
                        switch (tree->mStyle) {
                        case WindTree::BRANCH_STYLE_0:
                        case WindTree::BRANCH_STYLE_2:
                            branch->Draw(rc, tree, 0);
                            break;
                        case WindTree::BRANCH_STYLE_1:
                            branch->Draw(rc, tree, &mInstanceData[0]);
                            break;
                        case WindTree::BRANCH_STYLE_3:
                            branch->Draw(rc, tree, &mInstanceData[1]);
                            break;
                        default:
                            branch->Draw(rc, tree, 0);
                            break;
                        }
                    }
                }
            }
            {
                eastl::list<ISimInstance *, eastl::allocator>::iterator it;
                eastl::list<ISimInstance *, eastl::allocator>::iterator first;
                eastl::list<ISimInstance *, eastl::allocator>::iterator last;
                first = mTreeInfo[i][j].GetEdithObjList().begin();
                last = mTreeInfo[i][j].GetEdithObjList().end();
                for (it = first; it != last; ++it) {
                    ISimInstance *tree = *it;
                    EVec3 pos = tree->GetLastNodePos();
                    EVec3 offset = pos - mLastPositions[i][j];
                    branch->UpdateDrawPosition(offset);
                    mLastPositions[i][j] = pos;
                    if ((branch->VisibilityTest(*window) & 1) == 0) {
                        SetInstAlpha(branch, tree->mFade);
                        switch (tree->GetTreeType()) {
                        case WindTree::BRANCH_STYLE_0:
                        case WindTree::BRANCH_STYLE_2:
                            branch->Draw(rc, tree, 0);
                            break;
                        case WindTree::BRANCH_STYLE_1:
                            branch->Draw(rc, tree, &mInstanceData[0]);
                            break;
                        case WindTree::BRANCH_STYLE_3:
                            branch->Draw(rc, tree, &mInstanceData[1]);
                            break;
                        default:
                            branch->Draw(rc, tree, 0);
                            break;
                        }
                    }
                }
            }
        }
    }
}

// Gives a tree sixteen of the 36 branches: each quarter of the turn has nine, three for each of
// three directions. In one direction it takes the outer two, in the others one at random.
void TreeBranchManager::AssignRandomBranches(TreeInstance *instance)
{
    int branches[8];
    u32 direction = rand() % 3;
    for (u32 i = 0; i < 8; i++)
        branches[i] = rand() % 3;
    int lower;
    int upper;
    switch (direction) {
    case 0:
        lower = 3;
        upper = 6;
        break;
    case 1:
        lower = 0;
        upper = 6;
        break;
    case 2:
        lower = 0;
        upper = 3;
        break;
    default:
        lower = 0;
        upper = 3;
        break;
    }
    for (u32 i = 0; i < 4; i++)
        branches[i] += lower + i * 9;
    for (u32 i = 4; i < 8; i++)
        branches[i] += upper + (i - 4) * 9;
    int controller = GetBranchControllerForStyle((WindTree::eBranchStyle)instance->mBranchStyle);
    for (u32 i = 0; i < 8; i++)
        mTreeInfo[controller][branches[i]].Add(instance);
    for (u32 i = 0; i < 4; i++) {
        mTreeInfo[controller][i * 9 + direction * 3].Add(instance);
        mTreeInfo[controller][i * 9 + direction * 3 + 2].Add(instance);
    }
}

#ifdef NON_MATCHING
// The same for a tree that is an object on the lot. 9 of 175 words differ: direction and the
// controller's table trade s3 and s5. The TreeInstance one matches with the same body. Tried:
// direction as int and as an enum (which gives the right registers, but the switch then tests
// direction < 2 and is four words longer), the style in a local, both orders of the index sums,
// direction * 3 and the table in locals, and running offsets in the two loops that add 9.
void TreeBranchManager::AssignRandomBranches(ISimInstance *instance)
{
    int branches[8];
    u32 direction = rand() % 3;
    for (u32 i = 0; i < 8; i++)
        branches[i] = rand() % 3;
    int lower;
    int upper;
    switch (direction) {
    case 0:
        lower = 3;
        upper = 6;
        break;
    case 1:
        lower = 0;
        upper = 6;
        break;
    case 2:
        lower = 0;
        upper = 3;
        break;
    default:
        lower = 0;
        upper = 3;
        break;
    }
    for (u32 i = 0; i < 4; i++)
        branches[i] += lower + i * 9;
    for (u32 i = 4; i < 8; i++)
        branches[i] += upper + (i - 4) * 9;
    int controller = GetBranchControllerForStyle((WindTree::eBranchStyle)instance->GetTreeType());
    for (u32 i = 0; i < 8; i++)
        mTreeInfo[controller][branches[i]].Add(instance);
    for (u32 i = 0; i < 4; i++) {
        mTreeInfo[controller][i * 9 + direction * 3].Add(instance);
        mTreeInfo[controller][i * 9 + direction * 3 + 2].Add(instance);
    }
}
#endif

void TreeBranchManager::RemoveEdithObjectInstance(ISimInstance *instance)
{
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++)
            mTreeInfo[i][j].Remove(instance);
    }
}

void TreeBranchManager::RemoveMidLotObjectInstance(TreeInstance *instance)
{
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 36; j++)
            mTreeInfo[i][j].Remove(instance);
    }
}

void TreeBranchManager::Reset()
{
    for (u32 i = 0; i < 36; i++)
        mSprings[i]->Reset();
}

void TreeManager::Init()
{
    mWindForceMultiplier = 50.0f;
    field_0x14 = 20.0f;
    field_0x18 = 10.0f;
    mSprings[0] = new LinearSpring2D(13.0f, 4.0f, 500.0f);
    mSprings[1] = new LinearSpring2D(15.0f, 4.0f, 600.0f);
    mSprings[2] = new LinearSpring2D(10.0f, 4.0f, 800.0f);
    mSprings[3] = new LinearSpring2D(12.0f, 4.0f, 600.0f);
}

TreeManager *TreeManager::GetManager()
{
    if (!s_pTreeManager)
        s_pTreeManager = new TreeManager;
    return s_pTreeManager;
}

LinearSpring2D *TreeManager::GetTreeTrunkSpring(WindTree::eTreeType type)
{
    if (type < WindTree::NUM_TREE_TYPES)
        return mSprings[type];
    return 0;
}

void TreeManager::Reset()
{
    for (u32 i = 0; i < 4; i++)
        mSprings[i]->Reset();
}

void TreeManager::AnimateTree(u32 id, EACTrack *track, const EMat4 &mat, ERCharacter *character, EACNodeState *nodes)
{
    if (!id || !track)
        return;
    TreeInstance *tree = (TreeInstance *)id;
    LinearSpring2D *spring = TrunkManager()->GetTreeTrunkSpring((WindTree::eTreeType)tree->mBranchStyle);
    u32 count = NodeCount(tree->mAnim.Controller());
    for (u32 i = 2; i < count; i++) {
        EACNodeState state;
        spring->ComputeTipRotationTranslation(tree->GetLength(), tree->GetArea(), state.mRotation, state.mPosition, 1.0f);
        state.mScale = EVec3(1.0f);
        state.mFlags |= 1;
        EAnimController::Layer(1.0f, nodes[i], state);
    }
}

void TreeManager::AnimateEdithTree(u32 data, EACTrack *track, const EMat4 &mat, ERCharacter *character, EACNodeState *states)
{
    if (!data || !track)
        return;
    ISimInstance *tree = (ISimInstance *)data;
    LinearSpring2D *spring = TrunkManager()->GetTreeTrunkSpring((WindTree::eTreeType)tree->GetTreeType());
    u32 count = NodeCount(&tree->mAnimController);
    for (u32 i = 2; i < count; i++) {
        EACNodeState state;
        spring->ComputeTipRotationTranslation(1.0f, 1.0f, state.mRotation, state.mPosition, 1.0f);
        state.mScale = EVec3(1.0f);
        state.mFlags |= 1;
        EAnimController::Layer(1.0f, states[i], state);
    }
}
