#ifndef GAME_UI_TARGETS_S2C_INGTARGET_H
#define GAME_UI_TARGETS_S2C_INGTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/simulator/core/Inventory.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/simulator/core/InventoryItems.h"

// Wii: RefrigeratorIngredient, one slot of a fridge tab or the plate: 16 bytes on PS2. Only
// the token is used; the rest is unread here. Both shader getters fall back on 0x9F93FF74.
struct RefrigeratorIngredient {
    IngredientToken *mToken; // 0x0
    bool mFromInventory;     // 0x4: a byte on Wii; else the ingredient is bought
    u32 pad_0x8;
    int mCount;              // 0xC

    // Wii keeps these as functions; PS2 inlines them (INGTarget::UpdateCurrentItemInfo,
    // UpdatePlateShaders).
    u32 GetLargeShader()
    {
        if (mToken && mToken->GetLargeShaderSymbol())
            return mToken->GetLargeShaderSymbol();
        return 0x9f93ff74;
    }
    u32 GetShader()
    {
        if (mToken && mToken->GetSmallShaderSymbol())
            return mToken->GetSmallShaderSymbol();
        return 0x9f93ff74;
    }
    // Wii: eating takes the ingredient out of the family's inventory, or charges its price
    // (the token's second field) times the count.
    void ConsumeForMeal(int &cost)
    {
        if (mFromInventory) {
            InventoryItems *items = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (items)
                items->RemoveTokenItemOutOfLine(mToken->mID, mCount);
        } else {
            int price = 0;
            if (mToken)
                price = mCount * mToken->field_0x2;
            cost -= price;
        }
    }
};

// Wii: RefrigeratorTab, one tab of the fridge: 48 slots and their count, 0x308 bytes (from the
// stride in RefrigeratorManager::GetItem).
struct RefrigeratorTab {
    RefrigeratorIngredient mItems[48]; // 0x000
    int mCount;                        // 0x300
    u32 pad_0x304;

    RefrigeratorIngredient *GetItem(int i)
    {
        if (i >= mCount || i < 0)
            return 0;
        return &mItems[i];
    }
};

// Wii: RefrigeratorManager, the fridge's nine tabs.
struct RefrigeratorManager {
    RefrigeratorTab mTabs[9]; // 0x000

    // Wii's names. The tab of an ingredient is its type's ID less one; -1 for anything else.
    int GetTabFromIng(const IngredientToken *token); // 0x2BC158
    int GetTabIndexFromIngID(int id);                // 0x2BC190
    RefrigeratorIngredient *GetItem(int tab, int i)
    {
        if (tab >= 9)
            return 0;
        return mTabs[tab].GetItem(i);
    }
};

// Wii: PlateManager, the four ingredients on the plate. Out of line on Wii, inlined on PS2
// (INGTarget::EndDialog).
struct PlateManager {
    int mCost;                         // 0x00: ConsumeIngredients takes bought ones' prices off it
    RefrigeratorIngredient *mItems[4]; // 0x04

    RefrigeratorIngredient *GetItem(int i) { return mItems[i]; }
    int ReadyForMeal()
    {
        for (int i = 0; i < 4; i++)
            if (mItems[i])
                return 1;
        return 0;
    }
    IngredientToken *GetIngredient(int i)
    {
        if (!mItems[i])
            return 0;
        return mItems[i]->mToken;
    }
    void ConsumeIngredients()
    {
        for (int i = 0; i < 4; i++) {
            if (mItems[i]) {
                mItems[i]->ConsumeForMeal(mCost);
                mItems[i] = 0;
            }
        }
    }
    // Wii's name: makes the meal object from the four ingredients; false when it can't.
    static bool configure_object(s16 id, const IngredientToken *a, const IngredientToken *b,
                                 const IngredientToken *c, const IngredientToken *d); // 0x2A0EE8
};

// Wii: INGTarget, the ingredient (cooking) screen in s2c. PS2 vtable 0x4CE230: Draw is
// UIObjectBase's. A HelpDialogCallback is its second base, whose vptr the destructor stores at
// 0x88 (0x4CE218). The fields are Wii's less 0x24 (Wii keeps the second vptr at 0xA4), with
// the byte flags as 4-byte bools. Names ours.
class INGTarget : public UIObjectBase, public HelpDialogCallback {
public:
    UIStringGenerator field_0x8c; // 0x8c  Wii 0xB0
    UIStringGenerator field_0x94; // 0x94
    UIStringGenerator field_0x9c; // 0x9c
    UIStringGenerator field_0xa4; // 0xa4  Wii 0xC8
    u32 pad_0xac;
    int mObjectID;            // 0xb0  Wii 0xCC: passed to configure_object as an s16
    u32 mFilter;              // 0xb4  Wii 0xD0, the button filter the destructor pops
    HelpDialog mHelpDialog;   // 0xb8  Wii 0xD4
    u32 mHelpPage;      // 0x158  Wii 0x17C: which of the two help pages ShowHelpDialog opens
    RefrigeratorManager mFridge; // 0x15c   Wii 0x180
    PlateManager mPlate;         // 0x1ca4  Wii 0x1CC8
    int mCurrentTab;             // 0x1cb8  Wii 0x1CDC
    int mCurrentItem;            // 0x1cbc  Wii 0x1CE0
    int mCurrentMix;             // 0x1cc0  Wii 0x1CE4, a plate slot
    u32 pad_0x1cc4[2];
    f32 mDialogTimer;   // 0x1ccc  Wii 0x1CF0: counts down, then the dialog ends
    bool mDialogEnded;  // 0x1cd0  Wii 0x1CF4
    u32 pad_0x1cd4;
    bool mLoadScreens;  // 0x1cd8  Wii 0x1CFC: Update loads screens 0x47 and 0x4D once

    INGTarget();                                                   // 0x2A11E8
    virtual ~INGTarget();                                          // 0x2A23A0
    virtual void SetVariable(const char *name, const char *value); // 0x2A2580
    virtual int GetVariable(const char *name);                     // 0x2A2AC0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2A2F38, a u16 *
    virtual void Update();                                         // 0x2BC448

    // Reached through the HelpDialogCallback vtable, whose entry moves `this` back by 0x88.
    virtual void onHelpDialogSelection(int selection); // 0x2BC740

    void exit_ingredients_dialog_selection_callback(int selection); // 0x2BC7A0
    void ShowHelpDialog();                                          // 0x2BC7D0
    void SetFlashVisibilityState(bool visible);                     // 0x2BC838

    int EndDialog(bool accepted); // 0x2A3898

    void UpdateCurrentItemInfo();                    // 0x2BC508
    void UpdatePlateShaders();                       // 0x2BC5F8
    RefrigeratorIngredient *GetCurrentIngredient();  // 0x2BC6D8
    RefrigeratorIngredient *GetCurrentMixIngredient(); // 0x2BC720
    // The same as GetCurrentIngredient, which UpdateCurrentItemInfo inlines.
    RefrigeratorIngredient *GetCurrentIngredientInline()
    {
        return mFridge.GetItem(mCurrentTab, mCurrentItem);
    }

    // Wii: SetRefrigeratorLevel, a static setter the destructor calls with 0; PS2 inlines it.
    static int s_RefrigeratorLevel; // 0x4997F8, name ours
    // Wii: ING_HelpBodyIDs, the body string of each help page.
    static const char *ING_HelpBodyIDs[2]; // 0x4CAFB8
    static void SetRefrigeratorLevel(int level) { s_RefrigeratorLevel = level; }
    static void SetRefrigeratorLevelOutOfLine(int level); // 0x2BC1D0, GameData::GotoXamMode's
};

#endif
