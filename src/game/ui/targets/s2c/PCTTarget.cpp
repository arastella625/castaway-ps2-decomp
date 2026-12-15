#include "game/ui/targets/s2c/PCTTarget.h"
#include "engine/utility/EController.h"
#include "game/statemachine/StateMachineFlow.h"
#include "base/core/ewcs.h"
#include "game/simulator/core/cXObject.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/BBHTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// By the catalog name of the master selector, a leading quote left out.
int sort_selectors_by_name(const void *a, const void *b)
{
    const PCTTarget::cCellInfo *first = (const PCTTarget::cCellInfo *)a;
    const PCTTarget::cCellInfo *second = (const PCTTarget::cCellInfo *)b;
    if (first == second)
        return 0;
    ObjSelector *selector1 = ((ObjSelector *)first->mData)->GetMasterSelector();
    ObjSelector *selector2 = ((ObjSelector *)second->mData)->GetMasterSelector();
    const u16 *name1 = selector1->GetSelectorCatalogName();
    const u16 *text1 = name1;
    const u16 *name2 = selector2->GetSelectorCatalogName();
    const u16 *text2 = name2;
    if (text1 == text2)
        return 0;
    if (text1 == 0)
        return -1;
    if (text2 == 0)
        return 1;
    if (*name1 == '"')
        text1++;
    if (*name2 == '"')
        text2++;
    return ewcscmp(text1, text2);
}

int sort_cellinfo_by_cost(const void *a, const void *b)
{
    const PCTTarget::cCellInfo *first = (const PCTTarget::cCellInfo *)a;
    const PCTTarget::cCellInfo *second = (const PCTTarget::cCellInfo *)b;
    if (first == second)
        return 0;
    int price1 = first->GetPrice();
    int price2 = second->GetPrice();
    if (price1 == price2)
        return 0;
    return price1 < price2 ? -1 : 1;
}

int sort_walls_by_name(const void *a, const void *b)
{
    if (a == b)
        return 0;
    const FenceData *first = (const FenceData *)((const PCTTarget::cCellInfo *)a)->mData;
    const FenceData *second = (const FenceData *)((const PCTTarget::cCellInfo *)b)->mData;
    return ewcscmp(first->mName, second->mName);
}

int sort_wallpaper_by_name(const void *a, const void *b)
{
    if (a == b)
        return 0;
    const CatalogTile *first = (const CatalogTile *)((const PCTTarget::cCellInfo *)a)->mData;
    const CatalogTile *second = (const CatalogTile *)((const PCTTarget::cCellInfo *)b)->mData;
    return ewcscmp(first->mName, second->mName);
}

int sort_wallpaper_by_cost(const void *a, const void *b)
{
    const PCTTarget::cCellInfo *first = (const PCTTarget::cCellInfo *)a;
    const PCTTarget::cCellInfo *second = (const PCTTarget::cCellInfo *)b;
    if (first == second)
        return 0;
    int price1 = first->GetPrice();
    int price2 = second->GetPrice();
    if (price1 == price2) {
        const CatalogTile *tile1 = (const CatalogTile *)first->mData;
        const CatalogTile *tile2 = (const CatalogTile *)second->mData;
        return ewcscmp(tile1->mName, tile2->mName);
    }
    return price1 < price2 ? -1 : 1;
}

int sort_floors_by_name(const void *a, const void *b)
{
    if (a == b)
        return 0;
    const CatalogTile *first = (const CatalogTile *)((const PCTTarget::cCellInfo *)a)->mData;
    const CatalogTile *second = (const CatalogTile *)((const PCTTarget::cCellInfo *)b)->mData;
    return ewcscmp(first->mName, second->mName);
}

int sort_floors_by_cost(const void *a, const void *b)
{
    const PCTTarget::cCellInfo *first = (const PCTTarget::cCellInfo *)a;
    const PCTTarget::cCellInfo *second = (const PCTTarget::cCellInfo *)b;
    if (first == second)
        return 0;
    int price1 = first->GetPrice();
    int price2 = second->GetPrice();
    if (price1 == price2) {
        const CatalogTile *tile1 = (const CatalogTile *)first->mData;
        const CatalogTile *tile2 = (const CatalogTile *)second->mData;
        return ewcscmp(tile1->mName, tile2->mName);
    }
    return price1 < price2 ? -1 : 1;
}

void PCTTarget::static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    PCTTarget *target = (PCTTarget *)data->mUserData;
    if (target)
        target->GrabManipulatorCallback(data);
}

void PCTTarget::static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    PCTTarget *target = (PCTTarget *)data->mUserData;
    if (target)
        target->PlaceModeCallback(data);
}

void PCTTarget::static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    PCTTarget *target = (PCTTarget *)data->mUserData;
    if (target)
        target->HutPlaceModeCallback(data);
}

void PCTTarget::static_WallManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    PCTTarget *target = (PCTTarget *)data->mUserData;
    if (target)
        target->WallManipulatorCallback(data);
}

void PCTTarget::static_WallPainterCallback(const InteractorModule::Interactor::CallbackData *data)
{
    PCTTarget *target = (PCTTarget *)data->mUserData;
    if (target)
        target->WallPainterCallback(data);
}

void PCTTarget::static_FloorPainterCallback(const InteractorModule::Interactor::CallbackData *data)
{
    PCTTarget *target = (PCTTarget *)data->mUserData;
    if (target)
        target->FloorPainterCallback(data);
}

int PCTTarget::cCellInfo::GetPrice() const
{
    switch (mType) {
    case PCT_NONE:
        return 0;
    case PCT_OBJECT:
        return UISimulatorSupport::get_price((ObjSelector *)mData);
    case PCT_FENCE: {
        FenceData *fence = (FenceData *)mData;
        return fence ? fence->mPrice : 0;
    }
    case PCT_WALLPAPER:
    case PCT_FLOOR: {
        CatalogTile *tile = (CatalogTile *)mData;
        if (tile == 0)
            return 0;
        return tile->mPrice;
    }
    }
    return 0;
}

int PCTTarget::cCellInfo::GetName(u16 *name) const
{
    switch (mType) {
    case PCT_NONE:
        return false;
    case PCT_OBJECT:
    case PCT_HUT:
        return UISimulatorSupport::get_name((ObjSelector *)mData, name);
    case PCT_FENCE:
        if (mData == 0)
            return false;
        ewcscpy(name, ((FenceData *)mData)->mName);
        return true;
    case PCT_WALLPAPER:
    case PCT_FLOOR:
        if (mData == 0)
            return false;
        ewcscpy(name, ((CatalogTile *)mData)->mName);
        return true;
    }
    return false;
}

PCTTarget::cCellInfo *PCTTarget::get_cell_info_at_gridindex(u32 index) const
{
    return get_cell_info_at_gridindexInline(index);
}

// A tab past the last is refused; any other empties the grid and fills it for the tab's type.
bool PCTTarget::on_tab_changed()
{
    if (mTab > mTabCount)
        return false;
    if (mCells)
        delete[] mCells;
    const PCTTabInfo *tab = &mTabs[mTab];
    mCells = 0;
    mCellCount = 0;
    switch (tab->mType) {
    case PCT_NONE:
        return true;
    case PCT_OBJECT:
        on_tab_changed_objects(PCT_OBJECT);
        return true;
    case PCT_HUT:
        on_tab_changed_objects(PCT_HUT);
        return true;
    case PCT_FENCE:
        on_tab_changed_wall();
        return true;
    case PCT_WALLPAPER:
        on_tab_changed_wallpaper();
        return true;
    case PCT_FLOOR:
        on_tab_changed_floor();
        return true;
    }
    return true;
}

// False for a rating of 0 and for the skill ratings, which the dialog shows without a number.
bool PCTTarget::get_motive_rating_value(u32 index, u16 *text) const
{
    if (mMotiveValues[index] == 0)
        return false;
    if (UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[index]))
        return false;
    makeNumberString(mMotiveValues[index], text);
    return true;
}

bool PCTTarget::set_control_visible(const char *name, bool visible)
{
    return true;
}

bool PCTTarget::set_dialog_visible(bool visible, bool b, bool c)
{
    field_0x340 = c;
    if (visible) {
        UISimulatorSupport::ClearActionMenu();
        AptViewer_CallFunction("catShow", 0, 0, 0, 0);
    } else {
        AptViewer_CallFunction("catHide", 0, 0, 0, 0);
    }
    return true;
}

// The help for the tool in use: the grab tool, a building tool, or its removal mode.
bool PCTTarget::on_PCT_ShowHelp(int a)
{
    switch (mMode) {
    case 100:
    case 102:
    case 103:
    case 700:
        mHelp.SpawnHelpDialog("cat_grab_help", 0, false, 0);
        return true;
    case 200:
    case 300:
    case 400:
        mHelp.SpawnHelpDialog("cat_build_help", 0, false, 0);
        return true;
    case 201:
    case 301:
    case 401:
        mHelp.SpawnHelpDialog("cat_removal_help", 0, false, 0);
        return true;
    }
    return false;
}

// The answer to "delete this?": the first button does it.
void PCTTarget::delete_dialog_selection_callback(int selection)
{
    field_0xfc = 0;
    if (selection == 0) {
        UISimulatorSupport::DeleteObjectInHand();
        UISimulatorSupport::play_sound(0x7ce9a7a3);
        if (mBBH) {
            mBBH->SetBBHModeInline(2);
            mBBH->SetSellingPigInline(false);
            mBBH->SetCurrentPriceAndShaderID(0, 0);
        }
        mFireMarshall.UpdateFireCode();
    }
}

// Sell, store in the family's inventory (with a dialog when that is full), or nothing.
void PCTTarget::sell_dialog_selection_callback(int selection)
{
    field_0xfc = 0;
    if (selection == 0) {
        UISimulatorSupport::SellObjectInHand();
    } else if (selection == 1) {
        if (!UISimulatorSupport::PlaceObjectInHandToCurrentFamilyInventory())
            mHelp.SpawnHelpDialog("inv_full_dlg_title_shp", "inv_full_dlg_text_shp", 0, true, "ok");
        else
            UISimulatorSupport::play_sound(0x7ce9a7a3);
    } else {
        return;
    }
    mCanAfford = can_afford_selection();
    if (mBBH) {
        mBBH->SetBBHModeInline(2);
        mBBH->SetSellingPigInline(false);
        mBBH->SetCurrentPriceAndShaderID(0, 0);
    }
}

// The HUD shows what the object in hand would sell for. An object that came with the lot and
// isn't for sale turns the piggy bank off.
bool PCTTarget::PickedUpObject(cXObject *object, bool sell)
{
    bool pig = true;
    int value = 0;
    if (object) {
        if (object->GetWasPlacedByPlayer() || sell)
            value = UISimulatorSupport::GetObjectValue(object);
        else
            pig = false;
    }
    if (mBBH) {
        if (sell)
            mBBH->SetBBHModeInline(9);
        else
            mBBH->SetBBHModeInline(0);
        u32 shader = UISimulatorSupport::GetObjectIconFromObject(object);
        BBHPriceInfo price;
        price.mToolSet = true;
        price.mPrice[0] = value;
        price.mPrice[1] = 0;
        mBBH->SetSellingPigInline(pig);
        mBBH->SetCurrentPriceAndShaderID(&price, shader);
    }
    return true;
}

// The enable_free_items cheat affords anything in the grid, a disabled cell too.
bool PCTTarget::can_afford_selection() const
{
    cCellInfo *cell = GetSelectedCell();
    if (cell == 0)
        return false;
    int funds = GetSimulatorFunds();
    bool afford = funds >= cell->GetPriceInline();
    if (cell->mDisabled)
        afford = false;
    if (_globals.mEnableFreeItems)
        return true;
    return afford;
}

// Objects turn in 3D; fences, wallpapers and floors show their icon.
bool PCTTarget::update_object_shader()
{
    u32 index = mRow * 6 + mSelection;
    if (index >= mCellCount)
        return false;
    cCellInfo *cell = &mCells[index];
    if (cell == 0)
        return false;
    switch (cell->mType) {
    case PCT_NONE:
        return false;
    case PCT_OBJECT:
    case PCT_HUT: {
        u32 info[3];
        if (UISimulatorSupport::GetObjSelector3dDisplayInfo((ObjSelector *)cell->mData,
                                                            (ObjectDefinition *)info) == 0)
            return false;
        return Install3DObject("CAT_ObjDisp3D", info[0], info[1], info[2], 0) != 0;
    }
    case PCT_FENCE:
    case PCT_WALLPAPER:
    case PCT_FLOOR:
        if (cell->mIconShader == 0)
            return false;
        return Install2DObject("CAT_ObjDisp2D", cell->mIconShader, 0) != 0;
    }
    return false;
}

// Closes the catalog to place the selected thing, when the fire code and the funds allow it.
bool PCTTarget::on_PCT_EnterPlaceMode()
{
    cCellInfo *cell = GetSelectedCell();
    if (cell == 0)
        return false;
    switch (cell->mType) {
    case PCT_NONE:
        return false;
    case PCT_OBJECT:
    case PCT_FENCE:
    case PCT_WALLPAPER:
    case PCT_FLOOR:
    case PCT_HUT:
        if (!mFireMarshall.AllowPlacement())
            return false;
        if (!_globals.mEnableFreeItems) {
            int price;
            switch (cell->mType) {
            case PCT_OBJECT:
                price = UISimulatorSupport::get_price((ObjSelector *)cell->mData);
                break;
            case PCT_FENCE:
                price = cell->mData ? ((FenceData *)cell->mData)->mPrice : 0;
                break;
            case PCT_WALLPAPER:
            case PCT_FLOOR:
                price = cell->mData ? ((CatalogTile *)cell->mData)->mPrice : 0;
                break;
            case PCT_NONE:
            default:
                price = 0;
                break;
            }
            if (GetSimulatorFunds() < price)
                return false;
        }
        mPlacing = true;
        return set_dialog_visible(false, false, true);
    }
    return false;
}

void PCTTarget::ZeroInputCallback()
{
    field_0xfc = 0;
}

void PCTTarget::DialogClosedCallback()
{
    field_0xfc = 0;
}

// Leaves build/buy: back to the island (flow state 0x1A), or only closes the dialog when one is
// up. Wii calls BBHTarget::HideBuildBuyHUD and set_dialog_visible; PS2 has both inline.
bool PCTTarget::exit_build_buy()
{
    UISimulatorSupport::ClearActionMenu();
    field_0xa0 = true;
    UISimulatorSupport::set_interactor_to_null();
    mBBH->HideBuildBuyHUDInline();
    if (field_0xf8)
        set_dialog_visible_hidden(false);
    else
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
    return true;
}

// Opens the build/buy store screen (0x30) with the HUD hidden and the cursor taken away.
bool PCTTarget::launch_bbs()
{
    UISimulatorSupport::ClearActionMenu();
    mBBH->HideBuildBuyHUDInline();
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "BBS");
    mBBSFilter = pushAptButtonFilterALL("BBS");
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x30);
    return true;
}

// Flash may talk to the build/buy screens once neither screen 0x47 nor 0x2E is up.
bool PCTTarget::FlashScreenReady()
{
    UIScreenManager *screens = _globals.mScreenManager;
    if (screens->IsScreenManaged((UIScreenID)0x47))
        return false;
    return screens->IsScreenManaged((UIScreenID)0x2e) == false;
}
// Button 7 leaves build/buy unless the interactor is busy; then the HUD's funds and the fire
// warnings.
void PCTTarget::Update()
{
    switch (get_interactor_state()) {
    case 2:
    case 4:
    case 6:
    case 8:
        break;
    default:
        if (mController->GetCmdDown(7, mFilter)) {
            UISimulatorSupport::play_sound(0x48ae94f);
            exit_build_buy();
        }
        break;
    }
    if (mBBH && mBBH->IsBuildBuyHUDActiveInline())
        mBBH->UpdateBuildBuyHUDInline();
    mFireMarshall.LaunchWarnings();
}

// Wii's names, with static linkage there. The build tools' tabs, a mode in each category.
extern const PCTTarget::PCTTabInfo BB5TabInfoForTools[10]; // 0x4CF078

static inline const PCTTarget::PCTTabInfo *find_tab_info(int mode, const PCTTarget::PCTTabInfo *tabs,
                                                         u32 count)
{
    for (u32 i = 0; i < count; i++) {
        const PCTTarget::PCTTabInfo *tab = &tabs[i];
        if (tab && tab->mCategory == mode)
            return tab;
    }
    return 0;
}

static inline u32 get_title_icon(int mode)
{
    u32 icon = 0x679C2F42;
    switch (mode) {
    case 100:
    case 300:
    case 400:
    case 700: {
        const PCTTarget::PCTTabInfo *tab = find_tab_info(mode, BB5TabInfoForTools, 10);
        if (tab)
            icon = tab->mIconShader;
        break;
    }
    }
    return icon;
}

bool PCTTarget::install_bbs_icons(const PCTTabInfo *tabs, int count)
{
    if (tabs == 0 || count <= 0)
        return false;
    Install2DObject("BBS_titleIcn", get_title_icon(mMode), 0);
    for (int i = 0; i < count; i++) {
        const PCTTabInfo *tab = &tabs[i];
        if (tab && tab->mIconName)
            Install2DObject(tab->mIconName, tab->mIconShader, 0);
    }
    return true;
}
