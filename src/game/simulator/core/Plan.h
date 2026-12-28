#ifndef GAME_SIMULATOR_CORE_PLAN_H
#define GAME_SIMULATOR_CORE_PLAN_H

#include "common/EGlobal.h"
#include "common/Vector.h"
#include "common/eastl.h"
#include "common/types.h"

class ReconBuffer;
class ELocString;
class cXPerson;
struct InventoryTokens;

// What the word at 0x0C of a Plan points to: the plan's strings and shader symbols, as an
// Ingredient row's, and its catalog category. The struct's name and its fields' are ours.
struct PlanCatalog {
    u32 pad_0x0;            // 0x00
    const ELocEntry *mName; // 0x04
    const ELocEntry *mDesc; // 0x08
    u32 mSmallShader;       // 0x0c
    u32 mLargeShader;       // 0x10
    int mCategory;          // 0x14  what DoesPlanBelongInFilter tests; 1 is a one-off plan
};

// Wii: Plan, one thing a Sim can make: a row of the "Plan" quickdata table. The fields have no
// Wii names; these are ours, from the functions that read them.
class Plan {
public:
    // What it makes (mType). A plan of kind 4 or 5 makes neither an object nor a token.
    enum Type {
        kObject = 1,
        kToken = 2,
        kClothing = 3,
        kObjectAndToken = 6
    };
    // mRequirementKinds: a tool the tribe has, a skill, or the object it's made at.
    enum RequirementKind {
        kRequireTool = 1,
        kRequireSkill = 2,
        kRequireObject = 3
    };
    // mUnlockKinds. The kinds without a name here are notifications', see SendNotification.
    enum UnlockKind {
        kUnlockAtStart = 1,
        kUnlockSkillBonus = 9,
        kUnlockMinSkill = 0xB,
        kUnlockNeedTool = 0xC
    };

    s16 mID;   // 0x00  0 is an unused row
    s16 mType; // 0x02
    union {    // scope 0x43 reads the GUID's two halves
        int mGUID;
        struct {
            s16 mGUIDLow;  // 0x04
            s16 mGUIDHigh; // 0x06
        };
    };
    s16 mTokenID;                        // 0x08
    s16 pad_0xa;                         // 0x0a
    const PlanCatalog *mCatalog;         // 0x0c
    s16 mGroup;                          // 0x10  what UnlockGroupPlan matches
    s16 pad_0x12;                        // 0x12
    const InventoryTokens *mResource[5]; // 0x14
    VECTOR<u16> mResourceCount;          // 0x28
    VECTOR<u8> mRequirementKind;         // 0x2c
    VECTOR<u8> mRequirementType;         // 0x30
    VECTOR<u8> mRequirementLevel;        // 0x34
    VECTOR<u8> mCatalogMotive;           // 0x38
    VECTOR<u8> mCatalogValue;            // 0x3c
    VECTOR<u8> mBuildMotives;            // 0x40
    VECTOR<s8> mMotiveMin;               // 0x44
    VECTOR<s8> mMotiveMax;               // 0x48
    VECTOR<u16> mUnlockKind;             // 0x4c
    VECTOR<s16> mUnlockChance;           // 0x50  percent, or the bonus per skill point
    VECTOR<int> mUnlockValue;            // 0x54  the notification's value
    VECTOR<u16> mUnlockAmount;           // 0x58
    s16 mSkill;                          // 0x5c  the skill it improves, see GetSkillToImprove
    s16 field_0x5e;                      // 0x5e

    int GetName(ELocString &name) const;        // 0x1B1C50
    int GetDescription(ELocString &desc) const; // 0x1B1D28
    u32 GetLargeShaderSymbol() const;           // 0x1B1E00
    u32 GetSmallShaderSymbol() const;           // 0x1B1F30
    int ChargeTheSimForThePlan() const;         // 0x1B2060
    int DoesSimFillRequirement(int index, int objectKind) const; // 0x1B2258
    u32 GetRequirementShader(int index) const;  // 0x1B2410
    int GetRequirementName(int index, ELocString &name) const; // 0x1B26A0
    int PutItemInInventory() const;             // 0x1B2B20
    int GetToolUsed() const;                    // 0x1B2BA8
    int ClayOrSandRequired() const;             // 0x1B2CD8
    int TryToUnlockPlan(s16 kind, int value, cXPerson *person) const; // 0x1B2DA8
    int IsMadeAtObject(int objectKind) const;   // 0x1B3048

    int PutItemInHand() const;                  // 0x1DDFF8
    int PutItemOnGround() const;                // 0x1DE070
    int AddTokenToInventory() const;            // 0x1DE0C0
    s16 GetConstructionMotion() const;          // 0x1DE0F8
    s16 ResolveToolEnumToExistingToken(s16 tool) const;
    s16 GetResourcePile() const;                // 0x1DE198
    s16 GetTimeToMake() const;
    s16 GetSkillToImprove() const;              // 0x1DDF80
    // Wii core2; bodies in core2/Plan*.cpp.
    int GetResourceCount(int index) const;      // 0x1DDE50
    const InventoryTokens *GetResourceOutOfLine(int index) const; // 0x1DDDD8, GetResource
    int GetRequirementLevel(int index) const;   // 0x1DDE88
    int GetCatalogMotive(int index) const;      // 0x1DDEB8
    int GetCatalogValue(int index) const;       // 0x1DDF50

    // Wii keeps these as functions; PS2 inlines them.
    int GetNumberOfBuildMotives() const { return mBuildMotives.size(); }
    u16 GetResourceTokenID(int index) const; // 0x1DDD50  our name
    int GetNumberOfResources() const { return mResourceCount.size(); }
    int GetNumberOfRequirements() const { return mRequirementKind.size(); }
    int GetNumberOfMotivesForCatalog() const { return mCatalogMotive.size(); }
    inline const InventoryTokens *GetResource(int index) const;
    inline u32 GetRequirementType(int index) const;
    inline int UnlockedToStart() const;
    // The bodies PutItemInInventory and GetToolUsed inline; the names without Inline may be
    // functions elsewhere.
    inline int PutItemOnGroundInline() const;
};
STATIC_ASSERT(Plan_size, sizeof(Plan) == 0x60);

inline const InventoryTokens *Plan::GetResource(int index) const
{
    if (index >= mResourceCount.size())
        return 0;
    const InventoryTokens *resource = 0;
    switch (index) {
    case 0:
        resource = mResource[0];
        break;
    case 1:
        resource = mResource[1];
        break;
    case 2:
        resource = mResource[2];
        break;
    case 3:
        resource = mResource[3];
        break;
    case 4:
        resource = mResource[4];
        break;
    }
    return resource;
}

// A skill's number is one more than its person data index.
inline u32 Plan::GetRequirementType(int index) const
{
    if (index < mRequirementType.size()) {
        if (mRequirementKind[index] == kRequireSkill)
            return mRequirementType[index] - 1;
        return mRequirementType[index];
    }
    return 0;
}

// A plan is unlocked from the start when any of its ways to unlock is kind 1.
inline int Plan::UnlockedToStart() const
{
    for (int i = 0; i < mUnlockKind.size(); i++) {
        if (mUnlockKind[i] == kUnlockAtStart)
            return 1;
    }
    return 0;
}

// Anything made at an object goes on the ground.
inline int Plan::PutItemOnGroundInline() const
{
    for (int i = 0; i < mRequirementKind.size(); i++) {
        if (mRequirementKind[i] == kRequireObject)
            return 1;
    }
    return 0;
}

// Wii: PlanManager, made the first time it's asked for. Every plan is in one of the two lists,
// and the map says which.
class PlanManager {
public:
    typedef eastl::fixed_list<const Plan *, 400> PlanList;
    typedef eastl::fixed_map<s16, bool, 400> PlanMap;

    PlanMap mIsUnlocked;               // 0x0000  by plan ID
    PlanList mUnlocked;                // 0x25b4
    PlanList mLocked;                  // 0x388c
    eastl::list<int, eastl::allocator> mBalloons; // 0x4b64  thought balloons waiting; names ours
    int mBalloonTime;                  // 0x4b70
    int mBalloon;                      // 0x4b74  the one showing
    PlanList mUnusedList;              // 0x4b78  only the constructor touches it
    int field_0x5e50;                  // 0x5e50
    int field_0x5e54;                  // 0x5e54
    int mAnyPlanState;                 // 0x5e58  GetAnyPlan's: 1 once it's in the locked list

    static PlanManager *s_pPlanManager; // 0x4923A8  Wii: _pPlanManager
    static int cheatShowAllPlans;       // 0x4923AC
    // Wii: a bool. The PS2 code reads a word.
    static int cheatIgnoreRequirements; // 0x4923B0
    static int cheatIgnoreResources;    // 0x4923B4

    PlanManager(); // 0x1B3138

    static PlanManager *GetInstance();
    static PlanManager *GetInstanceInline()
    {
        if (s_pPlanManager == 0)
            s_pPlanManager = new PlanManager;
        return s_pPlanManager;
    }
    void LoadPlans();                 // 0x1B3338
    const Plan *GetPlan(int filter, const Plan *after, int objectKind);    // 0x1B3600
    const Plan *GetAnyPlan(int filter, const Plan *after, int objectKind); // 0x1B3738
    void SendNotification(s8 notification, s16 value, cXPerson *person);   // 0x1B3998
    int IsPlanUnlocked(s16 id);       // 0x1B3D90
    const Plan *GetPlanByID(s16 id);        // 0x1B3E98
    const Plan *GetPlanByGUID(int guid);    // 0x1B3FF8
    const Plan *GetPlanByTokenID(s16 token); // 0x1B4088
    void DoStream(ReconBuffer *buffer, int version); // 0x1B4150
    void Reset();                     // 0x1B42E0
    void LockEverything();            // 0x1B4398
    // Every caller passes 0 or 1 for a, and nothing reads it.
    bool UnlockPlan(s16 id, bool a, bool quiet);  // 0x1B4520
    bool UnlockGroupPlan(s16 group, bool quiet);  // 0x1B47A0
    void RelockPlan(s16 id);          // 0x1B49C0
    void Update();                    // 0x1B4B58
    int DoesPlanBelongInFilter(int filter, const Plan *plan, int objectKind); // 0x1B4C30
    int IsPlanMadeAtObject(const Plan *plan, int objectKind); // 0x1DE290
    void ToggleAllPlansInUI();        // 0x1DE2C8
    void ToggleIgnoreRequirements();  // 0x1DE2E0
    // Wii's name. Declared for KFTTarget::IsCraftingRequirementsMet.
    int IgnoringRequirements();       // 0x1DE2F8
    void ForceAllPlansToUnlock();     // 0x1DE308
    void ObjectPlanPlaced(int guid);  // 0x1DE388
};

#endif
