#ifndef GAME_UI_TARGETS_TSC5_ACTIONMENU_H
#define GAME_UI_TARGETS_TSC5_ACTIONMENU_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

class EResource;
class cXObject;

// The library's test of two strings (Wii: inside MenuItem::IsNamed).
bool operator==(const BString2 &a, const BString2 &b); // 0x25F9A0
bool operator!=(const BString2 &a, const BString2 &b); // 0x25FA98

// Wii: ActionMenu, the interaction menu (the Flash movie tsc5_interaction_menu). See
// docs/formats/ui.md. PS2 vtable 0x4D3DD8, which its destructor stores; H2DTarget's
// destructor deletes it through slot 1. Wii offsets are 0x1C more up to the menu item.
class ActionMenu : public UIObjectBase {
public:
    // Wii: ActionMenu::MenuItem, a menu entry: an Interaction at +4 and a BString2 at +0x44,
    // as its destructor frees them. 0x60 bytes as on the Wii: InitMenuStack stores the root's
    // address in the stack that follows it at 0xF0.
    //
    // The Interaction is a stand-in type: the game destroys it out of line, at Interaction's
    // destructor (0x24D488), where Interaction.h's inline destructor would be inlined.
    struct MenuInteraction {
        u8 pad_0x0[0x40];
        MenuInteraction();  // 0x24D338, Interaction's constructor by a second name
        ~MenuInteraction(); // 0x24D488, Interaction's destructor by a second name
    };
    struct MenuItem {
        cXObject *mObject;       // 0x00  Wii +0 (IsObjectInMenu compares it). Name ours.
        MenuInteraction mInteraction; // 0x04  Wii +4
        BString2 mText;          // 0x44  Wii +0x44
        void *mAptString;        // 0x48  freed with SimsAptFreeFunc. Name ours.
        u32 mIconShader;         // 0x4c  a shader id UpdateIcon installs, before mIcon. Name ours.
        EResource *mIcon;        // 0x50  a shader resource released with DelRef. Name ours.
        int mDisabled;           // 0x54  Wii: IsDisabled returns it
        MenuItem *mSubMenu;      // 0x58  Wii +0x58 (GetSubMenu)
        MenuItem *mNext;         // 0x5c  Wii +0x5C (GetNext)

        MenuItem();              // 0x2DFFB0
        ~MenuItem();             // 0x2E0000
        void AddSubItem(MenuItem *item);     // 0x2E0178
        MenuItem *GetNthItem(int n);         // 0x2E01E0
        int IsObjectInMenu(cXObject *object); // 0x2E0208
        void ClearMenu();        // 0x2E0280
        void Setup(cXObject *object, const Interaction *action, const BString2 &name, u32 icon,
                   ERShader *shader, bool a); // 0x2E0060
        // Wii: a real function; PS2 inlines it into ActionMenu::AddMenu.
        bool IsNamed(const BString2 &name) const { return mText == name; }
        // Wii: a real function; PS2 inlines it into ActionMenu::AcceptMenu.
        int IsDisabled() const { return mDisabled; }
        // Wii: a real function; PS2 inlines it into AddSubItem.
        void AddItem(MenuItem *item)
        {
            item->mNext = mNext;
            mNext = item;
        }
        MenuItem *GetNext();     // 0x2E0348
        MenuItem *GetSubMenu();  // 0x2E0350
        int GetMenuItemCount();  // 0x2E0358

        // ~MenuItem's body, inlined where ClearMenu deletes the next item and the submenu
        // while ActionMenu's destructor calls the out-of-line copy for the root.
        void Destroy()
        {
            ClearMenu();
            mText.~BString2();
            mInteraction.~MenuInteraction();
        }
    };

    int field_0x88;            // 0x88   Wii +0xA4, cleared by InitMenuStack
    int field_0x8c;            // 0x8c   Wii +0xA8, cleared by InitMenuStack
    MenuItem mRoot;            // 0x90   Wii +0xAC
    // Wii +0x10C and +0x12C: the open submenus, the root first, and the item selected in
    // each. Names ours.
    MenuItem *mMenuStack[8];   // 0xf0
    u32 mSelectedItem[8];      // 0x110
    int mFirstRow[8];          // 0x130  the list's first row in each, which imuRefresh gets
    int mMenuDepth;            // 0x150  Wii +0x16C, the top of mMenuStack. Name ours.
    int mIconShown;            // 0x154  Wii +0x170, a byte: an icon is installed. Name ours.
    int mFirstShown;           // 0x158  Wii +0x174: the row IMU_Choice gave. Name ours.
    u32 mControllerFilter;     // 0x15c  the EController filter PopControllerButtonFilter removes
    int mShown;                // 0x160  Wii +0x17C, a byte: DoHide acts only while set. Name ours.
    int field_0x164;           // 0x164  Wii +0x17D, a byte; DoHide clears it
    int mCloseRequested;       // 0x168  Wii +0x17E, a byte: CloseMenu sets it when the menu is
                               //        not up yet. Name ours.
    int field_0x16c;           // 0x16c  Wii +0x17F, a byte; CloseMenu also acts while set
    u32 field_0x170;           // 0x170
    void *mAptStrings[12];     // 0x174  Wii +0x184, freed with SimsAptFreeFunc. Name ours.
    cXObject *GetSelectedObject(); // 0x2DFAF8
    // Wii's names; HUDTarget's two functions of the same names inline them. An open submenu
    // with this object and name is used again.
    void AddMenu(cXObject *object, const BString2 &name, u32 icon, ERShader *shader)
    {
        MenuItem *item = mMenuStack[mMenuDepth]->GetSubMenu();
        while (item) {
            if (item->IsNamed(name) && item->mObject == object)
                break;
            item = item->GetNext();
        }
        if (item == 0) {
            item = new MenuItem;
            item->Setup(object, 0, name, icon, shader, false);
            mMenuStack[mMenuDepth]->AddSubItem(item);
        }
        mMenuDepth++;
        mMenuStack[mMenuDepth] = item;
    }
    void AddMenuItem(cXObject *object, const Interaction *action, const BString2 &name, u32 icon,
                     ERShader *shader, bool a) const
    {
        MenuItem *item = new MenuItem;
        item->Setup(object, action, name, icon, shader, a);
        mMenuStack[mMenuDepth]->AddSubItem(item);
    }
    // Wii's name, inlined on PS2 (H2DTarget::IsActionMenuFlashReady).
    bool IsActionMenuFlashReady() const { return field_0x1b4; }
    // Wii's names, inlined on PS2 (DirectInteractor::Update).
    bool IsMenuActive() const { return mShown && field_0x164 && !mCloseRequested; }
    bool IsGhostDisplay() const { return field_0x16c; }
    cXObject *field_0x1a4;     // 0x1a4  Wii +0x1B4: UpdateIcon stores the selected item's object
    int mDrawOne;              // 0x1a8  Wii +0x1B8, a byte: GetVariable's IMU_draw_one
    int mDirectControl;        // 0x1ac  Wii +0x1B9, a byte: GetVariable's IMU_DirectControl
    int field_0x1b0;           // 0x1b0  Wii +0x1BA, a byte: set by IMU_ShowCallback, cleared by hide
    bool field_0x1b4;          // 0x1b4  IsActionMenuFlashReady returns it
    int mArrowRight;           // 0x1b8  Wii +0x1BC, a byte: the right arrow shows while set
    int mArrowLeft;            // 0x1bc  Wii +0x1BD, a byte: the left arrow shows while set
    u32 field_0x1c0;           // 0x1c0
    int field_0x1c4;           // 0x1c4  Wii +0x1C2, a byte; TerminateMenu sets it in direct control
    BString2 field_0x1c8;      // 0x1c8  Wii +0x1C4
    int mHarvestCount;         // 0x1cc  the movie's IMU_count, shown by imuShowCount
    int mShownCount;           // 0x1d0  Wii +0x1CC: the count on screen. Name ours.
    f32 mCountTimer;           // 0x1d4  Wii +0x1D0: seconds the count stays up. Name ours.

    ActionMenu();                                                  // 0x2C1370
    virtual ~ActionMenu();                                         // 0x2C1B50
    virtual void SetVariable(const char *name, const char *value); // 0x2C2B00
    virtual int GetVariable(const char *name);                     // 0x2C29C8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2C2D40, a u16 *
    virtual void Update();                                         // 0x2C2370

    void SetupHarvestCount(int count);
    void BackOutMenu();         // 0x2C1FE8, Wii's name
    void AcceptMenu();          // 0x2C2158, Wii's name
    void SortSelectedSimToBottom(MenuItem *item, MenuItem *parent); // 0x2C3120, Wii's name
    inline int FillInMenu();    // Wii's name, inlined on PS2
    void TerminateMenu(bool a); // 0x2C28A0
    // Wii: GetSelectedItemIndex, inlined on PS2 (UpdateIcon).
    int GetSelectedItemIndex() const { return field_0x8c; }
    // Wii: GetCurrentSubMenu, inlined on PS2 (TerminateMenu).
    MenuItem *GetCurrentSubMenu() const { return mMenuStack[mMenuDepth]->GetSubMenu(); }
    int ShowMenu(bool a);       // 0x2C1E18, Wii's name
    // Wii: CompleteMenu and IsObjectInMenu, inlined on PS2 (HUDTarget's forwarders).
    void CompleteMenu() { mMenuDepth--; }
    // Wii: IsMenuAvailable, inlined on PS2 (HUDTarget::IsMenuAvailable): not while it is up.
    int IsMenuAvailable() const { return mShown ^ 1; }
    int IsObjectInMenu(cXObject *object) { return mRoot.IsObjectInMenu(object); }
    void CloseMenu(bool a); // 0x2DFCA0; SequenceManager::StartSequence passes false
    // Wii's body of CloseMenu, which HUDTarget::CloseMenu inlines. In ActionMenuInline.h,
    // since it needs DirectInteractor.h, which clashes with cXObjectPrims.cpp's own view.
    inline void CloseMenuInline(bool a);
    void Set2LineMoreEnable(bool on) { mDrawOne = on; } // Wii's name
    void SetBackdrop(bool on);         // 0x2E04C8
    void PopControllerButtonFilter();  // 0x2E0478
    void InitMenuStack();              // 0x2DFD30
    inline void InitMenuStackInline(); // its body, for GetLocalizable, which contains it
    // Wii's name; TerminateMenu calls it where the Wii calls DoHide.
    void DoHide();                     // 0x2C3090
    void DoRefresh(int a, int b);      // 0x2DFEF0  Wii's name ("imuRefresh")
    // Wii's name; VisibilityCallfunction calls it where the Wii calls UpdateIcon.
    void UpdateIcon();                 // 0x2C1D10
    // imuShow or imuRefresh with the three numbers, or imuHide; then the backdrop goes off.
    // Inline as well: DoHide inlines it, leaving the three buffers in its frame.
    void VisibilityCallfunction(bool show, int a, int b, int c, bool refresh); // 0x2DFB08
    inline void VisibilityCallfunctionInline(bool show, int a, int b, int c, bool refresh);
    void PushControllerButtonFilter(bool a); // 0x2E0388
    // The twelve "IMU_<nn>" names of the movie's list rows, from row 0 or from count - 6.
    void InstallGetLocalizationItems();          // 0x2DFD70
    void UpdateGetLocalizationItems(int count);  // 0x2DFE40
};

#endif
