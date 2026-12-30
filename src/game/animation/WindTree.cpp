#include "game/animation/WindTree.h"

#include "game/ISimInstance.h"
#include "game/level/EMidLotInstance.h"

extern "C" int rand(); // 0x47DC18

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

AngularSpring::~AngularSpring()
{
}

#ifdef NON_MATCHING
// 3 words short of 41: the only difference is the nops the game has before div.s.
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
#endif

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

#ifdef NON_MATCHING
// 2 words short of 42: the only difference is the nops the game has before div.s.
void LinearSpring2D::Init()
{
    f32 radius = mGirth * kInversePi;
    mInverseMass = 1.0f / mMass;
    mArea = radius * radius * kQuarterPi;
    mForce = EVec3(0.0f);
    CalculateConstants(100000.0f, 100.0f, 90.0f);
}
#endif

#ifdef NON_MATCHING
// 2 words short of 32: the only difference is the nops the game has before div.s.
void LinearSpring2D::CalculateConstants(f32 modulus, f32 scale, f32 damping)
{
    mModulus = modulus;
    mStiffness = scale * modulus * mArea / (mLength * mLength * mLength);
    f32 frequency = LibSqrtf(mStiffness / mMass) * kInverseTwoPi;
    mDamping = 2.0f * damping * frequency;
}
#endif

void LinearSpring2D::UpdatePosition(f32 dt)
{
    mPosition += dt * mVelocity + dt * (dt * 0.5f) * mAccel;
}

void LinearSpring2D::UpdateVelocity(f32 dt, EVec3 &accel)
{
    mVelocity += 0.5f * dt * (accel + mAccel);
}

TreeBranchManager *TreeBranchManager::GetManager()
{
    if (!s_pTreeBranchManager)
        s_pTreeBranchManager = new TreeBranchManager;
    return s_pTreeBranchManager;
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
