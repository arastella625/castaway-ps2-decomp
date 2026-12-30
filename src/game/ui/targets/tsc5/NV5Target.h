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
#include "game/ui/targets/tsc5/UIStringGenerator.h"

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

    NV5InteractorManager(); // 0x2CD180
    inline ~NV5InteractorManager();
    // Wii's name; PS2 inlines it in NV5Target::SetVariable.
    inline void EnterToolMode(NV5Target *target, int mode, UIInventoryItem *item);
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
    UIStringGenerator mItemNames;   // 0x08c Wii +0xa8, the grid's slots. Names ours, all three.
    UIStringGenerator mMotiveNames; // 0x094 Wii +0xb0
    UIStringGenerator mTabNames;    // 0x09c Wii +0xb8
    bool mMovieExists;   // 0x0a4 Wii +0xc0, set when the movie asks for "CAT_exists". Name ours.
    u32 mFilter;         // 0x0a8 Wii +0xc4, the button filter. Name ours.
    HelpDialog mHelp;    // 0x0ac
    int field_0x14c;     // 0x14c  cleared by the constructor
    u32 mSelectedItem;   // 0x150  the place in the current tab. Name ours.
    int mCurrentTab;     // 0x154  an index of mInventory's tabs. Name ours.
    int mPlacementMode;  // 0x158  Wii: an NV5ToolMode. 0 places the item, 1 grabs. Name ours.
    bool field_0x15c;    // 0x15c  the CAT_ObjDisp3D object is installed. Read as that only.
    bool mInteracting;   // 0x160  hidden for the placement mode. Name ours.
    UIInventoryManager mInventory;          // 0x164
    NV5InteractorManager mInteractorManager; // 0x228
    UISimulatorSupport::FireMarshall mFireMarshall; // 0x36c
    int mMotiveKinds[3];  // 0x41c what the item feeds and by how much. Names ours.
    int mMotiveValues[3]; // 0x428
    int mIsMale;          // 0x434 Wii +0x4E8, the player Sim's IsMale: whose clothes fit. Name ours.
    bool field_0x438;     // 0x438 Wii +0x4E9, from the Sim's person data: no eating or holding
    int mToolMode; // 0x43c Wii +0x4EA, a byte; InToolMode reads it

    // Wii: m_Mode, what the screen was opened for. 0 browses the family's inventory; 1 keeps
    // the items a Sim can carry, 2 the ones that can be planted (IsItemChoosable).
    static int m_Mode; // 0x499C38
    // Wii's names: what end_dialog leaves for the tree, the object's GUID and place in the
    // inventory, or the seed's token.
    static int m_ReturnGUID;              // 0x499C3C
    static s16 m_ReturnInventoryIndex;    // 0x499C40
    static s16 m_ReturnInventoryTokenId;  // 0x499C42

    static int m_restoreVisualTab[4]; // 0x499C48  Wii's name: each mode's last tab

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
    void InstallCurrentTabShaders(); // 0x2D05D0, Wii's name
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
