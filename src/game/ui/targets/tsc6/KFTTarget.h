#ifndef GAME_UI_TARGETS_TSC6_KFTTARGET_H
#define GAME_UI_TARGETS_TSC6_KFTTARGET_H

#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/Plan.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/core/HelpDialogCallback.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"
#include "game/ui/targets/tsc6/KFTInteractorManager.h"

class Plan;

// Wii: KFTResourceRecord, one resource a plan takes. Field names ours.
class KFTResourceRecord {
public:
    u32 mShader;   // 0x00
    BString2 mName; // 0x04
    int mHave;     // 0x08  how many the tribe's inventory holds
    int mNeed;     // 0x0c

    KFTResourceRecord() : mShader(0), mHave(0), mNeed(0) {}
    virtual ~KFTResourceRecord(); // 0x2F91B8, vtable 0x4D6430
};

// Wii: KFTPlaceToolSkillRecord, a place, tool or skill a plan requires.
class KFTPlaceToolSkillRecord {
public:
    u32 mShader;   // 0x00
    BString2 mName; // 0x04  the name, with ": <level>" when it has one
    int mMet;      // 0x08  Wii a byte

    KFTPlaceToolSkillRecord() : mShader(0), mMet(0) {}
    virtual ~KFTPlaceToolSkillRecord(); // 0x2F9210, vtable 0x4D6418
};

// Wii: KFTRecord, one plan in the list. Field names ours; AddRecord (0x2F1EA8) fills it. The Wii
// has its vptr first, so PS2 offsets are the Wii's less 4.
class KFTRecord {
public:
    KFTResourceRecord *mResources[5];           // 0x00
    KFTPlaceToolSkillRecord *mRequirements[3];  // 0x14
    s16 mPlanID;          // 0x20
    s16 mPlanType;        // 0x22  Plan +0x2
    int mGUID;            // 0x24
    u32 mSmallShader;     // 0x28
    u32 mLargeShader;     // 0x2c
    BString2 mName;        // 0x30
    BString2 mDescription; // 0x34
    int mMotives[3];      // 0x38  -1 for none
    BString2 mMotiveValues[3]; // 0x44
    int mNew;             // 0x50  Wii a byte; "KFT_NewInv" lists the records with it set

    KFTRecord()
        : mPlanID(0), mPlanType(0), mGUID(0), mSmallShader(0), mLargeShader(0), mNew(0)
    {
        int i;
        for (i = 0; i < 3; i++)
            mMotives[i] = -1;
        for (i = 0; i < 5; i++)
            mResources[i] = 0;
        for (i = 0; i < 3; i++)
            mRequirements[i] = 0;
    }
    virtual ~KFTRecord(); // 0x2F9268, vtable 0x4D6400
};

// Wii: KFTTarget, the crafting (kit) screen. PS2 vtable 0x4D63C0: UIObjectBase's slots with Draw
// inherited; a HelpDialogCallback is its second base. Wii offsets are 0x1C more from +0xEC on,
// 0x20 before it. Field names are ours unless they're the Wii's.
class KFTTarget : public UIObjectBase, public HelpDialogCallback {
public:
    UIStringGenerator mItemNames;          // 0x8c  "KFT_item<n>", 20
    UIStringGenerator mResourceIconNames;  // 0x94  5
    UIStringGenerator mPTSIconNames;       // 0x9c  3: place, tool, skill
    UIStringGenerator mMotiveIconNames;    // 0xa4  3
    UIStringGenerator mMotiveValueNames;   // 0xac  3
    UIStringGenerator mResourceValueNames; // 0xb4  5
    UIStringGenerator mResourceColorNames; // 0xbc  5
    UIStringGenerator mResourceNameNames;  // 0xc4  5
    UIStringGenerator mPTSColorNames;      // 0xcc  3
    UIStringGenerator mPTSNameNames;       // 0xd4  3
    u32 mFilter;                           // 0xdc  a button filter id the destructor pops
    int mMode;                             // 0xe0  the screen asked for, Wii's eKFTType
    int mBench;                            // 0xe4  the bench, when the mode is one
    int mIndex;                            // 0xe8  the record highlighted
    eastl::vector<KFTRecord *, eastl::allocator> mRecords; // 0xec  Wii +0x108
    HelpDialog mHelpDialog;                // 0xfc
    u32 field_0x19c;                       // 0x19c
    int mInToolMode;                       // 0x1a0  Wii InToolMode
    KFTInteractorManager mInteractorManager; // 0x1a4 Wii +0x1C8
    UISimulatorSupport::FireMarshall mFireMarshall; // 0x2ec Wii +0x324
    UIObjectBase *mNotifyTarget;           // 0x39c Wii +0x3CC, told KFTNotifyComplete
    // The player camera's state, kept by SetupCraftingCamera.
    int mCameraMode;                       // 0x3a0
    f32 mCameraZoom;                       // 0x3a4
    f32 mCameraTilt;                       // 0x3a8
    f32 mCameraMinZoom;                    // 0x3ac
    f32 mCameraMaxZoom;                    // 0x3b0
    f32 mCameraMinTilt;                    // 0x3b4
    f32 mCameraMaxTilt;                    // 0x3b8

    static s16 m_planCrafted; // 0x499DCC, the last plan accepted
    // The picture beside the title for each mode. Names ours.
    struct TitleIcon {
        int mMode;
        u32 mShader;
    };
    static TitleIcon m_titleIcons[34]; // 0x49A178
    static int m_lastMode;    // 0x49A288
    static int m_lastIndex;   // 0x49A28C
    // The huts. The last three words are what TestPlacementCostOK is asked about.
    struct HutData {
        int mPlanID;    // 0x00
        u32 mBlueprint; // 0x04
        u32 mGUID;      // 0x08
        int field_0xc;  // 0x0c
        int field_0x10; // 0x10
        int field_0x14; // 0x14
    };
    static HutData HutDataTable[39]; // 0x499DD0

    // Wii: whether the player has a plan of the type at the bench; inlined on PS2.
    static bool HasPlanType(int type, int bench)
    {
        const Plan *plan = PlanManager::GetInstance()->GetPlan(type, 0, bench);
        bool has = false;
        if (plan)
            has = true;
        return has;
    }

    KFTTarget(int mode, UIObjectBase *notify); // 0x2EFAC0
    virtual ~KFTTarget();                                          // 0x2F07B8
    virtual void SetVariable(const char *name, const char *value); // 0x2F0C30
    virtual int GetVariable(const char *name);                     // 0x2F1118, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2F15E0, a u16 *
    virtual void Update();                        // 0x2FA040

    // Wii's name: SetVariable calls it twice. The tree that opened the screen gets the result
    // only when GameData +0xBC is 3.
    int end_dialog(bool accepted);                // 0x2FA070
    void UpdatedSelectedItemInfo();               // 0x2F19D0
    void VisibilityCallFunction(bool visible);    // 0x2FA0F0
    char *GetUnavailableList();                   // 0x2FA1A8
    KFTRecord *GetCurrentItem();                  // 0x2FA2B8
    int IsCraftingRequirementsMet(KFTRecord *record); // 0x2FA2F8
    static int IsClothingType(int mode);          // 0x2FA3D0
    static int IsCraftingBenchType(int mode);     // 0x2FA3E0
    void DeleteAllRecords();                      // 0x2F0AC8
    void BlankAllGridItemShaders();               // 0x2F1C68
    void PopulateRecordsForMode(int mode);        // 0x2F1D90
    int AddRecord(const Plan *plan);              // 0x2F1EA8
    void SetupCraftingCamera();                   // 0x2F2D60
    void RestoreCamera();                         // 0x2FA738
    // Wii's names; PS2 inlines both.
    void EnterToolMode()
    {
        mInToolMode = 1;
        UnInstallAudio("KFT_SND_BROWSE");
    }
    void ExitToolMode()
    {
        mInToolMode = 0;
        InstallAudio("KFT_SND_BROWSE", 0x64AC15);
    }
    void ExitBBHMode(bool placed);
};

#endif
