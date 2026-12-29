#ifndef GAME_UI_TARGETS_TSC5_NV5TARGET_H
#define GAME_UI_TARGETS_TSC5_NV5TARGET_H

#pragma interface

#include "common/types.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/core/HelpDialogCallback.h"
#include "game/ui/targets/tsc5/UIInventoryItem.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

class BBHTarget;
class NV5Target;
class cXObject;
struct BBHPriceInfo;

// Wii: NV5InteractorManager, the inventory screen's placement mode, embedded in NV5Target:
// KFTInteractorManager's layout without the crafting record and timer.
class NV5InteractorManager {
public:
    UIDialog mDialog;       // 0x00
    HelpDialog mHelpDialog; // 0x94  the inventory-full message
    bool mDialogOpen;       // 0x134 cleared when the sell dialog is answered. Name ours.
    UIInventoryItem *mItem; // 0x138 the item being placed. Name ours.
    NV5Target *mTarget;     // 0x13c
    BBHTarget *mBBH;        // 0x140

    void ExitInteractionMode(); // 0x2E4848
    inline void ExitInteractionModeInline();
    void EnterGrabMode();       // 0x2CD5D8
    void EnterPlaceMode();      // 0x2CD2C8
    static void static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2E48A0
    static void static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData *data);  // 0x2E4940
    int GrabModeCallback(const InteractorModule::Interactor::CallbackData *data);  // 0x2CD778
    int PlaceModeCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2CD4C0
    void UpdateBBHState(BBHPriceInfo *price, u32 shader, int mode, bool sellingPig); // 0x2E48D0
    void CreateSellDialog(cXObject *object); // 0x2CD900
    void Sell_DialogSelectionCallback(int selection); // 0x2E49A0
    // Wii keeps these as functions; PS2 inlines them in NV5Target.
    inline void UpdateBBHStateInline(BBHPriceInfo *price, u32 shader, int mode, bool sellingPig);
    inline void Initialize();
    inline void Update();
};

// Wii: NV5Target, the inventory screen. (An earlier reading called it the build and buy
// catalog; its tabs hold the family's InventoryItems.) As MSOTarget, a UIObjectBase with a
// HelpDialogCallback second base at 0x88: the destructor (0x2CEA70, not matched yet) stores
// vtables 0x4D35E0 at +0x84 and 0x4D38A8 at +0x88. Draw is UIObjectBase's.
enum NV5_InventoryMode { }; // Wii's name, the constructor's argument

class NV5Target : public UIObjectBase, public HelpDialogCallback {
public:
    u32 pad_0x8c[0x31];
    u32 mSelectedItem;   // 0x150  the place in the current tab. Name ours.
    int mCurrentTab;     // 0x154  an index of mInventory's tabs. Name ours.
    u32 pad_0x158;
    bool field_0x15c;    // 0x15c  the CAT_ObjDisp3D object is installed. Read as that only.
    bool mInteracting;   // 0x160  hidden for the placement mode. Name ours.
    UIInventoryManager mInventory;          // 0x164
    NV5InteractorManager mInteractorManager; // 0x228
    UISimulatorSupport::FireMarshall mFireMarshall; // 0x36c
    u32 pad_0x41c[8];
    int mToolMode; // 0x43c Wii +0x4EA, a byte; InToolMode reads it

    // Wii: m_Mode, what the screen was opened for. 0 browses the family's inventory; 1 keeps
    // the items a Sim can carry, 2 the ones that can be planted (IsItemChoosable).
    static int m_Mode; // 0x499C38
    // Wii's names: what end_dialog leaves for the tree, the object's GUID and place in the
    // inventory, or the seed's token.
    static int m_ReturnGUID;              // 0x499C3C
    static s16 m_ReturnInventoryIndex;    // 0x499C40
    static s16 m_ReturnInventoryTokenId;  // 0x499C42

    NV5Target(NV5_InventoryMode mode);                             // 0x2CDCF8
    virtual ~NV5Target();                                          // 0x2CEA70
    virtual void SetVariable(const char *name, const char *value); // 0x2CED30
    virtual int GetVariable(const char *name);                     // 0x2CF420, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2CF998, a u16 *
    virtual void Update();                                         // 0x2E4DA8

    bool end_dialog(bool accepted, bool b); // 0x2CFE78, Wii's name
    void EnterToolMode(); // 0x2E4D18
    void ExitToolMode();  // 0x2E4D60
    void UpdatedSelectedItemInfo(); // 0x2D0010
    void ExitBBHMode();             // 0x2D0240
    // Hides or shows the screen's movie; hiding it also makes the build/buy HUD.
    void NV5VisibilityCallFunction(bool visible, bool interacting); // 0x2E4E00
    void RemoveItem(UIInventoryItem *item);      // 0x2E4F08, one of it, if it is the selected one
    UIInventoryItem *GetCurrentItem();           // 0x2E4FA8
    void SetCurrentTab(int tab);                 // 0x2E4FF0
    bool IsItemChoosable(UIInventoryItem *item); // 0x2E5020
    int GetNumTabs();                            // 0x2E50B0
    // Wii's names; lists for the movie with a comma after each entry. The items that can't be
    // chosen in mode 1 or 2, and how many there are of each item.
    char *GetUnavailableList();                  // 0x2D02E8
    char *GetCountList();                        // 0x2D0448
    bool AddObject(cXObject *object);            // 0x2E50D0
    static bool FlashScreenReady();                     // 0x2E5140
    void DoEatFromInventory(UIInventoryItem *item);  // 0x2E5188
    void DoPutInHand(UIInventoryItem *item);         // 0x2E5238
    bool DoWearFromInventory(UIInventoryItem *item); // 0x2E52E8, false with a sound when it failed
};

#endif
