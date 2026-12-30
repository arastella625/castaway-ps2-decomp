#ifndef GAME_UI_TARGETS_S2C_INGTARGET_H
#define GAME_UI_TARGETS_S2C_INGTARGET_H

#pragma interface

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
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
    int mAvailable;          // 0x8: how many the inventory still has. Name ours.
    int mCount;              // 0xC: how many are on the plate

    RefrigeratorIngredient(); // 0x2BC028
    inline void Initialize(const IngredientToken *token);
    // Wii's names. Each moves a helping, GetMealMultiplier of the ingredient, and the price of a
    // bought one. AvailableForMeal is a call here and inlined below: its body came later.
    bool MoveToFridge(int &cost);
    bool MoveToPlate(int &cost);
    void GetCostString(u16 *text, int cost, bool a);
    bool AvailableForMeal(int cost, bool onPlate); // 0x2BC0D0
    int GetMotValueInt(int kind);                  // 0x2BC068
    bool AvailableForMealInline(int cost, bool onPlate);
    bool AvailableOnPlate()
    {
        if (mToken == 0 || mCount <= 0)
            return false;
        return true;
    }
    // How many the inventory has; -1 for a bought one, which never runs out.
    int GetCount()
    {
        if (mToken == 0 || !mFromInventory)
            return -1;
        return mAvailable;
    }
    void GetName(u16 *text)
    {
        if (mToken) {
            ELocString name;
            if (mToken->GetName(name))
                ewcscpy(text, name);
        }
    }
    void GetDescription(u16 *text)
    {
        if (mToken) {
            ELocString description;
            if (mToken->GetDescription(description))
                ewcscpy(text, description);
        }
    }
    void GetMotValue(u16 *text, int kind)
    {
        if (mToken)
            UIObjectBase::makeNumberString(GetMotValueInt(kind), text);
    }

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
    const u32 *mType;                  // 0x304  its IngredientType row: the name at 0x4, the
                                       //        tab's two pictures at 0x8 and 0xc. Name ours.

    RefrigeratorTab()
    {
        mCount = 0;
        mType = 0;
    }
    void Initialize(const IngredientType *type)
    {
        mCount = 0;
        mType = (const u32 *)type;
    }
    // Wii's name; dropped when the tab is full.
    inline void AddIngredient(const IngredientToken *token);
    int GetCount() { return mCount; }
    void GetName(u16 *text)
    {
        if (mType)
            ewcscpy(text, *(const ELocString *)&mType[1]);
    }
    u32 GetShader(bool selected)
    {
        if (mType) {
            if (selected) {
                if (mType[2])
                    return mType[2];
            } else {
                if (mType[3])
                    return mType[3];
            }
        }
        return 0x9f93ff74;
    }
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
    void Initialize(int unused);                     // 0x2A0A80
    int GetTabFromIng(const IngredientToken *token); // 0x2BC158
    int GetTabIndexFromIngID(int id);                // 0x2BC190
    RefrigeratorTab *GetTab(u32 tab)
    {
        if (tab >= 9)
            return 0;
        return &mTabs[tab];
    }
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

    PlateManager()
    {
        for (int i = 0; i < 4; i++)
            mItems[i] = 0;
        mCost = 0;
    }
    RefrigeratorIngredient *GetItem(int i) { return mItems[i]; }
    int GetMealCost() { return mCost; }
    bool AddIngredient(RefrigeratorIngredient *item, int i); // 0x2A0D18
    bool RemoveIngredient(RefrigeratorIngredient *item, int i);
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

// Wii's name; EALTarget plays its cancel sound under it too.
extern const char *ING_SndCancel; // 0x4CAF88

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
    int mMode;                // 0xac  "ING_Mode": 1, or 2 for a group meal. Name ours.
    int mObjectID;            // 0xb0  Wii 0xCC: passed to configure_object as an s16
    u32 mFilter;              // 0xb4  Wii 0xD0, the button filter the destructor pops
    HelpDialog mHelpDialog;   // 0xb8  Wii 0xD4
    u32 mHelpPage;      // 0x158  Wii 0x17C: which of the two help pages ShowHelpDialog opens
    RefrigeratorManager mFridge; // 0x15c   Wii 0x180
    PlateManager mPlate;         // 0x1ca4  Wii 0x1CC8
    int mCurrentTab;             // 0x1cb8  Wii 0x1CDC
    int mCurrentItem;            // 0x1cbc  Wii 0x1CE0
    int mCurrentMix;             // 0x1cc0  Wii 0x1CE4, a plate slot
    int mGoRecipe;               // 0x1cc4  set by FCI_GoRecipe. Name ours.
    u32 pad_0x1cc8;
    f32 mDialogTimer;   // 0x1ccc  Wii 0x1CF0: counts down, then the dialog ends
    bool mDialogEnded;  // 0x1cd0  Wii 0x1CF4
    int field_0x1cd4;   // 0x1cd4  cleared by the constructor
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

    // Wii's names, all six.
    void InstallCurrentTabShaders();      // 0x2A3798
    char *GetCountList();                 // 0x2A34B0
    char *GetUnavailableList();           // 0x2A3608
    static int GetMealMultiplier();       // 0x2BC1E0
    static int m_sNumberOfItemsToTransfer; // 0x4997FC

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
    static int SetRefrigeratorLevelOutOfLine(int level); // 0x2BC1D0, returns the old level (GotoXamMode)
};

// Wii's names, in the Wii's order.
inline bool RefrigeratorIngredient::MoveToFridge(int &cost)
{
    if (mCount < INGTarget::GetMealMultiplier() || mToken == 0)
        return false;
    mAvailable += INGTarget::GetMealMultiplier();
    mCount -= INGTarget::GetMealMultiplier();
    if (!mFromInventory)
        cost -= mToken->field_0x2 * INGTarget::GetMealMultiplier();
    return true;
}

inline bool RefrigeratorIngredient::MoveToPlate(int &cost)
{
    if (!AvailableForMeal(cost, false))
        return false;
    mAvailable -= INGTarget::GetMealMultiplier();
    mCount += INGTarget::GetMealMultiplier();
    if (!mFromInventory && mToken)
        cost += mToken->field_0x2 * INGTarget::GetMealMultiplier();
    return true;
}

inline bool PlateManager::RemoveIngredient(RefrigeratorIngredient *item, int i)
{
    if (item == 0 || !item->AvailableOnPlate() || i < 0 || i >= 4)
        return false;
    mItems[i] = 0;
    item->MoveToFridge(mCost);
    return true;
}

// The price, in red when there is not enough for a helping.
inline void RefrigeratorIngredient::GetCostString(u16 *text, int cost, bool onPlate)
{
    if (mToken == 0 || text == 0)
        return;
    if (mToken->field_0x2 == 0)
        return;
    int length = 0;
    if (!AvailableForMeal(cost, onPlate)) {
        length = ewcslen(UISimulatorSupport::COLOR_RedText);
        ewcscpy(text, UISimulatorSupport::COLOR_RedText);
    }
    UIObjectBase::makeMoneyString(mToken->field_0x2 * INGTarget::GetMealMultiplier(),
                                  text + length, true);
}

inline bool RefrigeratorIngredient::AvailableForMealInline(int cost, bool onPlate)
{
    if (mToken == 0)
        return false;
    if (mCount > 0 && !onPlate)
        return false;
    if (mFromInventory)
        return mAvailable >= INGTarget::GetMealMultiplier();
    return true;
}

inline void RefrigeratorIngredient::Initialize(const IngredientToken *token)
{
    InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    if (inventory == 0)
        return;
    mToken = (IngredientToken *)token;
    if (token->field_0x2) {
        mFromInventory = false;
        mAvailable = -1;
    } else {
        mFromInventory = true;
        mAvailable = 0;
        int index = inventory->GetTokenItemIndexOutOfLine(token->mID);
        if (index >= 0) {
            InventoryItem *held = inventory->GetItem(index);
            if (held)
                mAvailable = held->GetCount();
        }
    }
}

// Adds one ingredient: a bought one has no count, the inventory's own has what it holds.
inline void RefrigeratorTab::AddIngredient(const IngredientToken *token)
{
    if (mCount >= 48)
        return;
    int n = mCount++;
    mItems[n].Initialize(token);
}

#endif
