#ifndef GAME_UI_TARGETS_S2C_PCTTARGET_H
#define GAME_UI_TARGETS_S2C_PCTTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

#include "game/interactor/Interactor.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

class BBHTarget;
struct BBHPriceInfo;
class EController;

// Wii's class names for the rows of the build catalog. Only what the catalog reads is here.
struct FenceData {
    u32 mIconShader;  // 0x0
    int mPrice;       // 0x4
    ELocString mName; // 0x8
    int mID;          // 0xc
};

// A wallpaper (Wii WallTile) and a floor (FloorTile) have the same head.
struct CatalogTile {
    int mPrice;       // 0x0
    ELocString mName; // 0x4
    u32 mIconShader;  // 0x8
    int mTab;         // 0xc  the catalog tab it is listed under
    u8 mListed;       // 0x10  0 leaves it out
};

// Wii: PCTTarget, the build/buy controller in s2c. PS2 vtable 0x4CE188: UIObjectBase's slots
// with Draw inherited, then the two dialog callbacks. Fields are mapped from the Wii's offsets
// as the functions below use them; the gaps are not read yet. Names ours.
class PCTTarget : public UIObjectBase {
public:
    // Wii: ePCTType. Names ours.
    enum ePCTType {
        PCT_NONE,
        PCT_OBJECT,
        PCT_FENCE,
        PCT_WALLPAPER,
        PCT_FLOOR,
        PCT_HUT
    };

    // Wii: PCTTabInfo, one tab of the catalog.
    struct PCTTabInfo {
        int mType;           // 0x0  ePCTType
        s16 mCategory;       // 0x4  the object's category, or the tile's tab
        u16 mSubcategories;  // 0x6  a mask; 0 takes every object of the category
        u32 mIconShader;     // 0x8
        u32 field_0xc;       // 0xc
        const char *mIconName; // 0x10  the movie's icon
    };

    // Wii: cCellInfo, one thing for sale.
    struct cCellInfo {
        int mType;       // 0x00  ePCTType
        int mID;         // 0x04  a GUID, or the fence's or tile's number
        u32 mIconShader; // 0x08
        bool mDisabled;  // 0x0c  can_afford_selection refuses it. Name ours.
        int field_0x10;  // 0x10
        void *mData;     // 0x14  an ObjSelector, a FenceData or a CatalogTile

        int GetPrice() const;           // 0x2BF8B8
        int GetName(u16 *name) const;  // 0x2AE650
        int GetPriceInline() const
        {
            switch (mType) {
            case PCT_NONE:
                return 0;
            case PCT_OBJECT:
                return UISimulatorSupport::get_price((ObjSelector *)mData);
            case PCT_FENCE:
                return mData ? ((FenceData *)mData)->mPrice : 0;
            case PCT_WALLPAPER:
            case PCT_FLOOR:
                return mData ? ((CatalogTile *)mData)->mPrice : 0;
            }
            return 0;
        }
    };

    static int m_SavedToolIndex;      // 0x499850, Wii's names
    static int m_SavedObjectTabIndex; // 0x499854
    static int m_SavedPaperTabIndex;  // 0x499858
    static int m_SavedFloorTabIndex;  // 0x49985C
    static bool InitializeStaticData(); // 0x2BF940

    u32 pad_0x88[2];
    UIStringGenerator mMotiveNames; // 0x90  Wii 0xAC, the rating icons in the movie. Name ours.
    u32 mFilter;         // 0x98  Wii 0xB4, the controller filter Update reads the button with
    u32 pad_0x9c;
    bool field_0xa0;     // 0xa0  Wii 0xBC, set by exit_build_buy
    u8 pad_0xa4[0xc];
    PCTTabInfo *mTabs;   // 0xb0
    u32 mTabCount;       // 0xb4
    u32 mTab;            // 0xb8
    int mRow;            // 0xbc  the first row shown, six cells to a row
    int mSelection;      // 0xc0  the cell within the grid
    cCellInfo *mCells;   // 0xc4
    u32 mCellCount;      // 0xc8
    bool mShow2D;        // 0xcc  Wii 0xE8, the picture or the model is shown. Names ours.
    bool mShow3D;        // 0xd0  Wii 0xE9
    int mMotiveKinds[4]; // 0xd4  the selected object's ratings (get_motive_rating_value)
    int mMotiveValues[4]; // 0xe4
    bool mPlacing;       // 0xf4  on_PCT_EnterPlaceMode sets it. Name ours.
    bool field_0xf8;     // 0xf8  Wii 0x10D: exit_build_buy closes the dialog instead of leaving
    u32 field_0xfc;      // 0xfc  cleared by both dialog callbacks
    u8 pad_0x100[0x94];
    HelpDialog mHelp;    // 0x194
    bool mCanAfford;     // 0x234  can_afford_selection's last answer
    int mPrice;          // 0x238  Wii 0x25C, the price of one of what is being placed. Name ours.
    u32 mShader;         // 0x23c  its icon. Name ours.
    BBHTarget *mBBH;     // 0x240  Wii 0x264, the build/buy HUD
    u8 pad_0x244[0x10];
    UISimulatorSupport::FireMarshall mFireMarshall; // 0x254  Wii 0x278
    EController *mController; // 0x304  Wii 0x320
    u32 pad_0x308;
    int mMode;           // 0x30c  Wii ePCTMode
    u8 pad_0x310[0x24];
    int mToolCell;       // 0x334  the tool the tools' tab opens on. Name ours.
    u32 mBBSFilter;      // 0x338  Wii 0x350, the "BBS" button filter launch_bbs pushes
    u32 pad_0x33c;
    bool field_0x340;    // 0x340  Wii 0x355, set_dialog_visible's third argument
    u32 mNoFloorShader;  // 0x344  Wii 0x358: taking up this floor pays nothing. Name ours.
    int mBBSCursorRef;   // 0x348  Wii 0x35C, the "Secondary PCT BBS" cursor reference. Name ours.

    enum ePCTMode { }; // Wii's name
    PCTTarget(ePCTMode mode);                                      // 0x2AE6E8
    virtual ~PCTTarget();                                          // 0x2AF9E8
    virtual void SetVariable(const char *name, const char *value); // 0x2AFDB0
    virtual int GetVariable(const char *name);                     // 0x2B0400, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2B0990, a u16 *
    virtual void Update();                                         // 0x2B1018
    virtual void ZeroInputCallback();                              // 0x2C0140
    virtual void DialogClosedCallback();                           // 0x2C0148

    // Wii: set_dialog_visible(bool, bool, bool), inline on PS2 where its callers pass
    // constants. The show branch is not needed yet.
    bool set_dialog_visible_hidden(bool keep)
    {
        field_0x340 = keep;
        AptViewer_CallFunction("catHide", 0, 0, 0, 0);
        return true;
    }

    // The show branch, for constants.
    bool set_dialog_visible_shown(bool keep)
    {
        field_0x340 = keep;
        UISimulatorSupport::ClearActionMenu();
        AptViewer_CallFunction("catShow", 0, 0, 0, 0);
        return true;
    }
    inline void OpenTools();
    inline bool on_tab_changedInline();

    // Wii's names, here to the end.
    bool set_dialog_visible(bool visible, bool b, bool c); // 0x2BFD60
    bool set_control_visible(const char *name, bool visible); // 0x2BFD58, does nothing
    cCellInfo *get_cell_info_at_gridindex(u32 index) const; // 0x2BFBC8
    cCellInfo *get_cell_info_at_gridindexInline(u32 index) const
    {
        u32 cell = mRow * 6 + index;
        if (cell < mCellCount)
            return &mCells[cell];
        return 0;
    }
    // can_afford_selection and on_PCT_EnterPlaceMode have the test the other way round.
    cCellInfo *GetSelectedCell() const
    {
        u32 cell = mRow * 6 + mSelection;
        if (cell >= mCellCount)
            return 0;
        return &mCells[cell];
    }
    bool get_motive_rating_value(u32 index, u16 *text) const; // 0x2BFCE8
    bool can_afford_selection() const; // 0x2B2288
    bool calc_motive_ratings();        // 0x2B2090
    bool on_selection_changed();       // 0x2B1A80
    bool update_object_shader();       // 0x2B1F78
    bool on_PCT_EnterPlaceMode();      // 0x2B1C88
    bool on_PCT_SetVisible(bool visible); // 0x2B1DC8
    bool enter_place_mode(cCellInfo *cell); // 0x2B2CE0
    bool on_PCT_ShowHelp(int a);       // 0x2BFDC8
    bool on_tab_changed();             // 0x2BFC08
    bool on_tab_changed_objects(ePCTType type); // 0x2B11B0
    bool on_tab_changed_wall();        // 0x2B1488, the fences
    bool on_tab_changed_wallpaper();   // 0x2B1630
    bool on_tab_changed_floor();       // 0x2B1840
    void delete_dialog_selection_callback(int selection); // 0x2BFF20
    void sell_dialog_selection_callback(int selection);   // 0x2BFF98
    bool PickedUpObject(cXObject *object, bool sell);     // 0x2C0060

    // The tools of the catalog. cell is what to build, 0 for the first of its kind; place is
    // false for the removing tool, whose price then counts as a sale.
    bool enter_tool_mode(ePCTType type, bool atCursor);     // 0x2B2380
    void NotifyWantsFearsSystemOfPurchase(ObjSelector *selector); // 0x2C0138, empty
    bool enter_hut_mode(cCellInfo *cell, bool place);       // 0x2B3DB8
    bool enter_wall_mode(cCellInfo *cell, bool place);      // 0x2B3658
    bool enter_wallpaper_mode(cCellInfo *cell, bool place); // 0x2B3FA0
    bool enter_floor_mode(cCellInfo *cell, bool place);     // 0x2B4590
    BBHPriceInfo calc_wall_value(const InteractorModule::Interactor::CallbackData *data);      // 0x2B3C58
    BBHPriceInfo calc_floor_tile_value(const InteractorModule::Interactor::CallbackData *data); // 0x2B4A30
    BBHPriceInfo calc_wallpaper_value(const InteractorModule::Interactor::CallbackData *data); // 0x2B41C0

    bool install_bbs_icons(const PCTTabInfo *tabs, int count); // 0x2B5128

    void GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2B2630
    bool PlaceModeCallback(const InteractorModule::Interactor::CallbackData *data);       // 0x2B3270
    bool HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData *data);    // 0x2B3480
    bool WallManipulatorCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2B38C0
    bool WallPainterCallback(const InteractorModule::Interactor::CallbackData *data);     // 0x2B42C8
    bool FloorPainterCallback(const InteractorModule::Interactor::CallbackData *data);    // 0x2B47B0
    static void static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData *data);     // 0x2BF778
    static void static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data);    // 0x2BF7A8
    static void static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2BF7D8
    static void static_WallManipulatorCallback(const InteractorModule::Interactor::CallbackData *data);     // 0x2BF808
    static void static_WallPainterCallback(const InteractorModule::Interactor::CallbackData *data);         // 0x2BF838
    static void static_FloorPainterCallback(const InteractorModule::Interactor::CallbackData *data);        // 0x2BF868

    bool exit_build_buy(); // 0x2C0150
    // Wii: what the build/buy interactor is doing; Update leaves the button alone in states
    // 2, 4, 6 and 8.
    int get_interactor_state() const; // 0x2B4B90
    bool on_undo();        // 0x2B5010
    bool launch_bbs();     // 0x2C01F0
    static bool FlashScreenReady(); // 0x2C0290
};

// Orders for qsort over the cells. Wii's names; the cost ones put equal prices in name order.
int sort_selectors_by_name(const void *a, const void *b); // 0x2BF420
int sort_cellinfo_by_cost(const void *a, const void *b);  // 0x2BF4E8
int sort_selectors_by_selector_name(const void *a, const void *b); // 0x2AE468
int sort_walls_by_name(const void *a, const void *b);     // 0x2BF548
int sort_wallpaper_by_name(const void *a, const void *b); // 0x2BF598
int sort_wallpaper_by_cost(const void *a, const void *b); // 0x2BF5E8
int sort_floors_by_name(const void *a, const void *b);    // 0x2BF688
int sort_floors_by_cost(const void *a, const void *b);    // 0x2BF6D8

#endif
