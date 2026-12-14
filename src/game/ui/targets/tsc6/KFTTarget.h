#ifndef GAME_UI_TARGETS_TSC6_KFTTARGET_H
#define GAME_UI_TARGETS_TSC6_KFTTARGET_H

#include "common/eastl.h"
#include "common/types.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/tsc6/KFTInteractorManager.h"

// A requirement of a crafting recipe, as IsCraftingRequirementsMet reads it. Names ours.
struct KFTIngredient {
    u32 pad_0x0[2];
    int mHave;  // 0x8
    int mNeed;  // 0xc
};
struct KFTTool {
    u32 pad_0x0[2];
    int mOwned; // 0x8  Wii a byte
};
// Wii: KFTRecord, one recipe in the list. The Wii has a word before the ingredients.
class KFTRecord {
public:
    KFTIngredient *mIngredients[5]; // 0x00  Wii +4
    KFTTool *mTools[3];             // 0x14  Wii +0x18
};
class UIObjectBase;

// Wii: KFTTarget, the crafting (kit) screen. Only the functions decompiled so far are
// declared, as plain member functions; the fields are only the ones they touch. Wii offsets
// are 0x1C more from +0xEC on, 0x20 before it.
class KFTTarget {
public:
    u32 pad_0x0[0x20];
    int mCursorRef;                               // 0x80  Wii +0xA0
    u32 pad_0x84[0x1a];
    eastl::vector<KFTRecord *, eastl::allocator> mRecords; // 0xec  Wii +0x108
    u32 pad_0xfc[0x2a];
    KFTInteractorManager mInteractorManager;      // 0x1a4 Wii +0x1C8
    UISimulatorSupport::FireMarshall mFireMarshall; // 0x2ec Wii +0x324
    u8 pad_after_marshall[0x39c - 0x2ec - sizeof(UISimulatorSupport::FireMarshall)];
    UIObjectBase *mNotifyTarget;                  // 0x39c Wii +0x3CC, told KFTNotifyComplete. Name ours.

    void Update();                                // 0x2FA040
    // Wii's name: SetVariable calls it twice. The tree that opened the screen gets the result
    // only when GameData +0xBC is 3.
    int end_dialog(bool accepted);                // 0x2FA070
    void UpdatedSelectedItemInfo();               // 0x2F19D0
    void VisibilityCallFunction(bool visible);    // 0x2FA0F0
    char *GetUnavailableList();                   // 0x2FA1A8
    int IsCraftingRequirementsMet(KFTRecord *record); // 0x2FA2F8
};

#endif
