#ifndef GAME_ANIMATION_WINDTREE_H
#define GAME_ANIMATION_WINDTREE_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3.h"
#include "common/eastl.h"
#include "common/types.h"
#include "game/level/InstanceData.h"

class ERC;
class BranchInstance;
class ERLevel;
struct EQuat;
class ISimInstance;
class TreeInstance;

// How trees move in the wind: a spring per branch direction and per kind of trunk.

// Wii: the WindTree namespace, for these enums. Value names ours.
namespace WindTree {
enum eBranchStyle { BRANCH_STYLE_0, BRANCH_STYLE_1, BRANCH_STYLE_2, BRANCH_STYLE_3 };
enum eBranchAnimControllers { BRANCH_CONTROLLER_0, BRANCH_CONTROLLER_1, NUM_BRANCH_CONTROLLERS };
enum eBranchOrientation { NUM_BRANCH_ORIENTATIONS = 36 };
enum ePalmBranchType { PALM_BRANCH_TYPE_0, PALM_BRANCH_TYPE_1, PALM_BRANCH_TYPE_2 };
enum eTreeType { NUM_TREE_TYPES = 4 };
}

// Wii: AngularSpring, a branch as a bar on a torsion spring. PS2 offsets are the Wii's less 4:
// the vptr comes after the data here. Where the Wii names no field, the name is ours, from the
// beam formulas in CalculateConstants.
class AngularSpring {
public:
    EVec3 mDirection;       // 0x00  the branch at rest, normalized
    EVec3 mRotationAxis;    // 0x0c  Wii: InitRotationalAxis
    EVec3 mPlaneNormal;     // 0x18  Wii: InitPlaneNormal
    EVec3 field_0x24;       // 0x24
    EVec3 mCurrentOrient;   // 0x30  Wii: ComputeCurrentBranchOrient
    f32 mGirth;             // 0x3c
    f32 mModulus;           // 0x40
    f32 mDamping;           // 0x44
    f32 mLength;            // 0x48  the direction's length before it was normalized
    f32 mMass;              // 0x4c
    f32 mInertia;           // 0x50  mass * length squared / 3
    f32 mInverseInertia;    // 0x54
    f32 mStiffness;         // 0x58
    f32 mAngle;             // 0x5c
    f32 mTwistAngle;        // 0x60
    f32 mAngularVelocity;   // 0x64
    f32 mTwistVelocity;     // 0x68
    f32 mAngularAccel;      // 0x6c
    f32 mTwistAccel;        // 0x70
    bool mActive;           // 0x74  a byte on Wii
    EVec3 field_0x78;       // 0x78
    EVec3 mWindForce;       // 0x84  the wind's direction times its speed
    f32 field_0x90;         // 0x90
    f32 field_0x94;         // 0x94

    AngularSpring(const EVec3 &direction, f32 mass, f32 girth, bool active); // 0x117858
    virtual ~AngularSpring();                                                // 0x123C40

    // Wii's names.
    void Init();                                                // 0x117960
    void InitRotationalAxis();                                  // 0x123C90
    void InitPlaneNormal();                                     // 0x117AA8
    void Update(f32 dt);                                        // 0x117B90
    void UpdateAngularAcceleration(f32 dt);                     // 0x117D90
    void UpdateExternalTorque();                                // 0x118268
    void ComputeCurrentBranchOrient();                          // 0x118348
    void CalculateConstants(f32 modulus, f32 scale, f32 damping); // 0x123D40
    void UpdateAngle(f32 dt);                                   // 0x123DE8
    void UpdateAngularVelocity(f32 dt, f32 accel, f32 twistAccel); // 0x123E40

    // Wii: a function, inlined on PS2 (TreeBranchManager::Reset).
    void Reset()
    {
        mAngle = 0.0f;
        mTwistAngle = 0.0f;
        mAngularVelocity = 0.0f;
        mTwistVelocity = 0.0f;
        mAngularAccel = 0.0f;
        mTwistAccel = 0.0f;
        mActive = true;
    }
};

// Wii: LinearSpring2D, a trunk whose tip moves in the plane. Offsets are the Wii's less 4.
class LinearSpring2D {
public:
    f32 mLength;       // 0x00
    f32 mGirth;        // 0x04
    f32 mMass;         // 0x08
    f32 mInverseMass;  // 0x0c
    f32 mModulus;      // 0x10
    f32 mArea;         // 0x14
    f32 mStiffness;    // 0x18
    f32 mDamping;      // 0x1c
    EVec3 mPosition;   // 0x20
    EVec3 mVelocity;   // 0x2c
    EVec3 mAccel;      // 0x38
    EVec3 mForce;      // 0x44

    // Wii: a function, inlined on PS2 (TreeManager::Init).
    LinearSpring2D(f32 length, f32 girth, f32 mass)
        : mLength(length), mGirth(girth), mMass(mass), mPosition(0.0f), mVelocity(0.0f), mAccel(0.0f)
    {
        Init();
    }
    virtual ~LinearSpring2D(); // 0x123F00

    void Init();                                                  // 0x123F30
    void CalculateConstants(f32 modulus, f32 scale, f32 damping); // 0x123FD8
    void Update(f32 dt);                                          // 0x118570  Wii's names
    void UpdateAcceleration(f32 dt);                              // 0x118720
    // Both are for a point `height` up a trunk `full` high.
    void ComputeTipRotationTranslation(f32 height, f32 full, EQuat &rotation, EVec3 &offset,
        f32 scale);                                               // 0x118848
    EVec3 ComputeRotationAxis();                                  // 0x118A48
    void UpdatePosition(f32 dt);                                  // 0x124058
    void UpdateVelocity(f32 dt, EVec3 &accel);                    // 0x124108

    // Wii: a function, inlined on PS2 (TreeManager::Reset).
    void Reset()
    {
        mPosition.Set(0.0f);
        mVelocity.Set(0.0f);
        mAccel.Set(0.0f);
    }
};

// Wii: BranchTreeInfo, who uses one branch.
struct BranchTreeInfo {
    eastl::list<TreeInstance *, eastl::allocator> mMopList;   // 0x00  Wii: GetMopList
    eastl::list<ISimInstance *, eastl::allocator> mEdithList; // 0x0c  Wii: GetEdithObjList

    // Wii: functions, inlined on PS2. Init is an empty loop in TreeBranchManager::Init.
    BranchTreeInfo() : mMopList(eastl::allocator()), mEdithList(eastl::allocator()) {}
    void Init() {}
    eastl::list<TreeInstance *, eastl::allocator> &GetMopList() { return mMopList; }
    eastl::list<ISimInstance *, eastl::allocator> &GetEdithObjList() { return mEdithList; }
    void Add(ISimInstance *instance)
    {
        mEdithList.push_back(instance);
        asm volatile(""); // emits nothing; see ListNodeBase::insert
    }
    void Add(TreeInstance *instance)
    {
        mMopList.push_back(instance);
        asm volatile(""); // emits nothing; see ListNodeBase::insert
    }
    void Remove(ISimInstance *instance) { mEdithList.remove(instance); }
    void Remove(TreeInstance *instance) { mMopList.remove(instance); }
};

// What ComputeMidLotData fills in for each branch. This is the level's MidLotObject
// (EMidLotInstance.h), which can't come in here: that header needs this one.
struct BranchMidLotData {
    EVec3 mPosition;  // 0x00
    EVec3 mRotation;  // 0x0c  Euler angles
    EVec3 mScale;     // 0x18
    u32 mCharacterID; // 0x24
    u32 mModelID;     // 0x28
    u32 mAnimID;      // 0x2c
    int field_0x30;   // 0x30
    int field_0x34;   // 0x34
    int field_0x38;   // 0x38

    BranchMidLotData() : mCharacterID(0), mModelID(0), mAnimID(0), field_0x30(0), field_0x34(0), field_0x38(0) {}
};

// Wii: TreeBranchManager, two sets of 36 branches, one for each direction, that all trees share.
class TreeBranchManager {
public:
    EVec3 mLastPositions[2][36];       // 0x0000
    BranchInstance *mBranches[2][36];  // 0x0360
    AngularSpring *mSprings[36];       // 0x0480
    BranchMidLotData mMidLotData[2][36]; // 0x0510
    InstanceData mInstanceData[2];     // 0x15f0  by controller: what the branches are lit by. Name ours
    BranchTreeInfo mTreeInfo[2][36];   // 0x1a38
    f32 mWindForceMultiplier;          // 0x20f8  Wii: GetWindForceMultiplier
    f32 field_0x20fc;                  // 0x20fc  Init sets 2
    ERLevel *mLevel;                   // 0x2100

    static TreeBranchManager *s_pTreeBranchManager; // 0x491EE0

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }

    TreeBranchManager();                                                       // 0x118B90
    void Init();                                                               // 0x118FF8
    void InitAddtionalPalmBranchInstances();                                   // 0x1191B8
    void BuildBranchDigests(u32 controller);                                   // 0x1192D0
    EVec3 GetBranchDirection(WindTree::eBranchOrientation orientation);        // 0x119D58
    static TreeBranchManager *GetManager();                                    // 0x1241A8
    void Draw(ERC *erc);                                                       // 0x11A110  Wii's name
    void ComputeMidLotData();                                                  // 0x124208
    u32 GetBranchCharID(WindTree::eBranchAnimControllers controller);          // 0x124350
    u32 GetBranchModelID(WindTree::eBranchAnimControllers controller);         // 0x124388
    AngularSpring *CreateAngularSpring(EVec3 &direction, f32 mass, f32 girth, bool active); // 0x1243C8
    EVec3 GetBranchCompositeEulerRotation(WindTree::eBranchOrientation orientation); // 0x119C30
    AngularSpring *GetBranchSpring(WindTree::eBranchOrientation orientation);  // 0x124430
    EVec3 &GetLastPosition(u32 style, u32 orientation);                        // 0x124440
    void SetLastPosition(const EVec3 &position, u32 style, u32 orientation);   // 0x124488
    void SetLevel(ERLevel *level);                                             // 0x1244E8
    void DoAnimation();                                                        // 0x124590
    void DoLightingCalculations(u32 controller);                               // 0x119430  Wii's name
    void Update();                                                             // 0x118DE8  Wii's name
    void RemoveEdithObjectInstance(ISimInstance *instance);                    // 0x124630
    void RemoveMidLotObjectInstance(TreeInstance *instance);                   // 0x1246D0
    void AssignRandomBranches(TreeInstance *instance);                         // 0x1196C8
    void AssignRandomBranches(ISimInstance *instance);                         // 0x119970
    void Reset();                                                              // 0x124770
    // Wii's name: the node callback that a branch gives its animation controller.
    static void AnimateBranch(u32 id, class EACTrack *track, const struct EMat4 &mat,
        class ERCharacter *character, struct EACNodeState *nodes);             // 0x119E28

    // Wii: a function, inlined on PS2.
    u32 GetPalmBranchModelID(WindTree::ePalmBranchType type)
    {
        switch (type) {
        case WindTree::PALM_BRANCH_TYPE_0:
            return 0x711cce9f;
        case WindTree::PALM_BRANCH_TYPE_1:
            return 0xd05a984d;
        case WindTree::PALM_BRANCH_TYPE_2:
            return 0x1bf1e367;
        }
        return 0x711cce9f;
    }
    // Wii: a function, inlined on PS2. Only style 2 uses the second controller.
    int GetBranchControllerForStyle(WindTree::eBranchStyle style)
    {
        switch (style) {
        case WindTree::BRANCH_STYLE_0:
            return 0;
        case WindTree::BRANCH_STYLE_1:
            return 0;
        case WindTree::BRANCH_STYLE_2:
            return 1;
        case WindTree::BRANCH_STYLE_3:
            return 0;
        }
        return 0;
    }
};

// Wii: TreeManager, the four trunks' springs.
class TreeManager {
public:
    LinearSpring2D *mSprings[4]; // 0x00
    f32 mWindForceMultiplier;    // 0x10  Wii: GetWindForceMultiplier
    f32 field_0x14;              // 0x14  Init sets 20
    f32 field_0x18;              // 0x18  Init sets 10

    static TreeManager *s_pTreeManager; // 0x491EE4

    TreeManager() { Init(); }
    void Init();                                                  // 0x11A6B8
    // Wii's names: the node callbacks of a tree of the lot's surroundings and of an object with
    // a tree's sway.
    static void AnimateTree(u32 id, class EACTrack *track, const struct EMat4 &mat,
        class ERCharacter *character, struct EACNodeState *nodes); // 0x11A8C8
    static void AnimateEdithTree(u32 data, class EACTrack *track, const struct EMat4 &mat,
        class ERCharacter *character, struct EACNodeState *states); // 0x11AA38
    static TreeManager *GetManager();                             // 0x1247B8
    LinearSpring2D *GetTreeTrunkSpring(WindTree::eTreeType type); // 0x124808
    void Reset();                                                 // 0x124830
    void Update();                                                // 0x11A5A8  Wii's name
};

#endif
