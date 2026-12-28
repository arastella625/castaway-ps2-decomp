// CTilePt's members are called here, not inlined.
#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/s2c/PCTTarget.h"
#include "engine/utility/EController.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/Vector.h"
#include "game/interactor/FloorPainter.h"
#include "game/interactor/GrabManipulator.h"
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/WallManipulator.h"
#include "game/interactor/WallPainter.h"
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
inline bool PCTTarget::on_tab_changedInline()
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

bool PCTTarget::on_tab_changed()
{
    return on_tab_changedInline();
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
        BBHPriceInfo price(value, 0, true);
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

bool PCTTarget::enter_hut_mode(cCellInfo *cell, bool place)
{
    InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams params;
    params.mPlayer = 0;
    params.mUserData = (int)this;
    params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_HutPlaceManipulatorCallback;
    params.mFireMarshall = (UISimulatorSupport::FireMarshall *)&mFireMarshall;
    mPlacing = place;
    if (mBBH)
        mBBH->SetBBHModeInline(1);
    return InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

bool PCTTarget::enter_wall_mode(cCellInfo *cell, bool place)
{
    InteractorModule::WallManipulator::WallManipulatorParams params;
    params.mPlayer = 0;
    params.mUserData = (int)this;
    params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_WallManipulatorCallback;
    params.mFireMarshall = &mFireMarshall;
    if (!cell || cell->mID == 1) {
        params.mFence = 0;
        params.mStyle = 1;
        params.mData = UISimulatorSupport::GetFenceDataFromWallStyle(1);
    } else {
        if (cell->mType != PCT_FENCE || !cell->mData)
            return false;
        params.mFence = 1;
        params.mStyle = cell->mID;
        params.mData = (FenceData *)cell->mData;
    }
    params.mAvailable = InteractorModule::WallManipulator::CalculateAvailableItemCount(
        cell ? cell->GetPriceInline() : 0);
    mPlacing = place;
    if (place)
        params.mRemove = 0;
    else
        params.mRemove = 1;
    if (mBBH) {
        if (place)
            mBBH->SetBBHModeInline(3);
        else
            mBBH->SetBBHModeInline(6);
    }
    return InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

// EGlobal's wallpapers (Wii GetWallSet) and fences, next to its floors.
static inline VECTOR<CatalogTile *> *GetWallSet()
{
    return (VECTOR<CatalogTile *> *)_globals.mWallSet;
}

static inline VECTOR<FenceData *> *GetFenceSet()
{
    return *(VECTOR<FenceData *> **)&_globals.field_0x18c[0];
}

bool PCTTarget::enter_wallpaper_mode(cCellInfo *cell, bool place)
{
    InteractorModule::WallPainter::WallPainterParams params;
    params.mPlayer = 0;
    params.mUserData = (int)this;
    params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_WallPainterCallback;
    if (cell) {
        params.mIndex = cell->mID;
        params.mTile = (CatalogTile *)cell->mData;
    } else {
        params.mTile = (*GetWallSet())[0];
        params.mIndex = 0;
    }
    params.mAvailable = InteractorModule::WallPainter::CalculateAvailableItemCount(
        cell ? cell->GetPriceInline() : 0);
    mPlacing = place;
    if (place)
        params.mRemove = 0;
    else
        params.mRemove = 1;
    if (place)
        mBBH->SetBBHModeInline(5);
    else
        mBBH->SetBBHModeInline(8);
    return InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

bool PCTTarget::enter_floor_mode(cCellInfo *cell, bool place)
{
    InteractorModule::FloorPainter::FloorPainterParams params;
    params.mPlayer = 0;
    params.mUserData = (int)this;
    params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_FloorPainterCallback;
    params.mStock = 0;
    params.mPlaceMode = place;
    if (cell) {
        params.field_0x18 = cell->mID;
        params.mShader = (InteractorModule::FloorPaintShader *)cell->mData;
    } else {
        params.mShader = (InteractorModule::FloorPaintShader *)(*_globals.mFloorSet)[0];
        params.field_0x18 = 0;
    }
    params.mCount = InteractorModule::FloorPainter::CalculateAvailableItemCount(
        cell ? cell->GetPriceInline() : 0);
    mPlacing = place;
    if (place)
        mBBH->SetBBHModeInline(4);
    else
        mBBH->SetBBHModeInline(7);
    return InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

// The plain wall costs 1 a section.
static inline int GetWallPrice(VECTOR<FenceData *> *fences, int style)
{
    if (style == 1)
        return 1;
    for (FenceData **fence = fences->begin(); fence != fences->end(); ++fence) {
        if (*fence && (*fence)->mID == style)
            return (*fence)->mPrice;
    }
    return 0;
}

BBHPriceInfo PCTTarget::calc_wall_value(const InteractorModule::Interactor::CallbackData *callback)
{
    BBHPriceInfo price;
    InteractorModule::WallManipulator::CallbackData *data =
        (InteractorModule::WallManipulator::CallbackData *)callback;
    if (!data)
        return price;
    price.mToolSet = *(bool *)&data->mArmed;
    if (mPlacing) {
        price.mPrice[1] = abs(data->mCount);
        price.mPrice[2] = mPrice;
        price.mPrice[0] = abs(data->mCount * mPrice);
    } else {
        VECTOR<FenceData *> *fences = GetFenceSet();
        for (InteractorModule::FenceSellCount *sold = data->mSold.mpBegin; sold != data->mSold.mpEnd; ++sold) {
            price.mPrice[0] += GetWallPrice(fences, sold->mStyle) * sold->mCount;
            price.mPrice[1] += sold->mCount;
        }
    }
    return price;
}

BBHPriceInfo PCTTarget::calc_wallpaper_value(const InteractorModule::Interactor::CallbackData *callback)
{
    BBHPriceInfo price;
    InteractorModule::WallPainter::CallbackData *data =
        (InteractorModule::WallPainter::CallbackData *)callback;
    if (!data)
        return price;
    price.mToolSet = *(bool *)&data->mArmed;
    if (mPlacing) {
        price.mPrice[0] = abs(data->mCount * mPrice);
        price.mPrice[1] = data->mCount;
        price.mPrice[2] = mPrice;
    } else {
        VECTOR<CatalogTile *> *walls = GetWallSet();
        int count = walls->size();
        for (InteractorModule::PatternSellCount *sold = data->mSold.mpBegin; sold != data->mSold.mpEnd; ++sold) {
            if (sold->mPattern < count) {
                CatalogTile *tile = (*walls)[sold->mPattern];
                if (tile) {
                    price.mPrice[0] += tile->mPrice * sold->mCount;
                    price.mPrice[1] += sold->mCount;
                }
            }
        }
    }
    return price;
}

// The catalog opens where it was left; a new game forgets the places.
bool PCTTarget::InitializeStaticData()
{
    m_SavedToolIndex = 0;
    m_SavedObjectTabIndex = 0;
    m_SavedPaperTabIndex = 0;
    m_SavedFloorTabIndex = 0;
    return true;
}

void SetUIStatusText(const char *format, ...); // 0x32BD38, Wii's name; a debug line

// The catalog's tools tab, opened on the tool used last.
inline void PCTTarget::OpenTools()
{
    mMode = 600;
    mToolCell = m_SavedToolIndex;
    mTabs = (PCTTabInfo *)BB5TabInfoForTools;
    mTabCount = 10;
    launch_bbs();
}

// What the fence tool reports: 0 built or removed, 4 left, 5 the next tool, 6 the price moved,
// 7 the fence list wanted, 8 backed out, 9 a fence picked up from the lot, 10 undo.
bool PCTTarget::WallManipulatorCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    InteractorModule::WallManipulator::CallbackData *data =
        (InteractorModule::WallManipulator::CallbackData *)callback;
    if (data) {
        switch (data->mState) {
        case 4:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible_shown(false);
            UISimulatorSupport::play_sound(0x048AE94F);
            SetUIStatusText(0);
            return true;
        case 5:
            enter_wallpaper_mode(0, false);
            SetUIStatusText(0);
            return true;
        case 0: {
            BBHPriceInfo price = calc_wall_value(data);
            int total = price.mPrice[0];
            if (mPlacing) {
                SetSimulatorFunds(GetSimulatorFunds() - total);
                UISimulatorSupport::play_sound(0xADC9A334);
            } else {
                total = (int)((f32)total * 1.0f);
                SetSimulatorFunds(GetSimulatorFunds() + total);
                UISimulatorSupport::play_sound(0x590D3A50);
            }
            mCanAfford = can_afford_selection();
            if (mBBH) {
                mBBH->SetCurrentPriceAndShaderID(0, 0);
                mBBH->SetSellingPigInline(false);
            }
            SetUIStatusText(0);
            return true;
        }
        case 6: {
            BBHPriceInfo price = calc_wall_value(data);
            if (!mPlacing)
                price.mPrice[0] = (int)((f32)price.mPrice[0] * 1.0f);
            if (mBBH) {
                mBBH->SetCurrentPriceAndShaderID(&price, mShader);
                mBBH->SetSellingPigInline(price.mPrice[0] != 0);
            }
            SetUIStatusText("WallManipulator: %d segments, $%d\n", data->mCount, price.mPrice[0]);
            return true;
        }
        case 7:
            mTab = 0;
            {
                bool keep = true;
                on_tab_changedInline();
                UISimulatorSupport::set_interactor_to_null();
                set_dialog_visible_shown(keep);
            }
            return true;
        case 9:
            if (mBBH) {
                mBBH->SetBBHModeInline(3);
                if (data->mPicked && *data->mPicked) {
                    mPrice = (*data->mPicked)->mPrice;
                    mShader = (*data->mPicked)->mIconShader;
                }
            }
            return true;
        case 8:
            UISimulatorSupport::play_sound(0x048AE94F);
            UISimulatorSupport::set_interactor_to_null();
            if (mMode == 200)
                set_dialog_visible_shown(false);
            else
                OpenTools();
            return true;
        case 10:
            return on_undo();
        }
    }
    return false;
}

// The same for the wallpaper tool. 5 goes on to the floors.
bool PCTTarget::WallPainterCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    InteractorModule::WallPainter::CallbackData *data =
        (InteractorModule::WallPainter::CallbackData *)callback;
    if (data) {
        switch (data->mState) {
        case 4:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible_shown(false);
            UISimulatorSupport::play_sound(0x048AE94F);
            SetUIStatusText(0);
            return true;
        case 0: {
            BBHPriceInfo price = calc_wallpaper_value(data);
            if (!mPlacing)
                price.mPrice[0] = (int)((f32)price.mPrice[0] * 1.0f);
            if (price.mPrice[0]) {
                int funds = GetSimulatorFunds();
                u32 sound;
                if (mPlacing) {
                    funds -= price.mPrice[0];
                    sound = 0x37E66560;
                } else {
                    funds += price.mPrice[0];
                    sound = 0x590D3A50;
                }
                SetSimulatorFunds(funds);
                UISimulatorSupport::play_sound(sound);
            }
            mCanAfford = can_afford_selection();
            if (mBBH) {
                mBBH->SetCurrentPriceAndShaderID(0, 0);
                mBBH->SetSellingPigInline(false);
            }
            SetUIStatusText(0);
            return true;
        }
        case 5:
            enter_floor_mode(0, false);
            SetUIStatusText(0);
            return true;
        case 6: {
            BBHPriceInfo price = calc_wallpaper_value(data);
            if (!mPlacing)
                price.mPrice[0] = (int)((f32)price.mPrice[0] * 1.0f);
            if (mBBH) {
                mBBH->SetCurrentPriceAndShaderID(&price, mShader);
                mBBH->SetSellingPigInline(price.mPrice[0] != 0);
            }
            return true;
        }
        case 7:
            launch_bbs();
            return true;
        case 9:
            if (mBBH) {
                mBBH->SetBBHModeInline(5);
                if (data->mPicked && *data->mPicked) {
                    mPrice = (*data->mPicked)->mPrice;
                    mShader = (*data->mPicked)->mIconShader;
                }
                mPlacing = true;
            }
            return true;
        case 8:
            UISimulatorSupport::play_sound(0x048AE94F);
            UISimulatorSupport::set_interactor_to_null();
            if (mMode == 300)
                set_dialog_visible_shown(false);
            else
                OpenTools();
            return true;
        case 10:
            return on_undo();
        }
    }
    return false;
}

// FloorPainter's report with what state 9 adds: the floor picked up from the lot.
struct FloorPickedData : InteractorModule::FloorPainter::CallbackData {
    InteractorModule::FloorPaintShader **mPicked; // 0x1c
};

// The same for the floor tool. 5 goes round to the fences.
bool PCTTarget::FloorPainterCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    FloorPickedData *data = (FloorPickedData *)callback;
    if (data) {
        switch (data->mState) {
        case 4:
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible_shown(false);
            SetUIStatusText(0);
            UISimulatorSupport::play_sound(0x048AE94F);
            return true;
        case 5:
            SetUIStatusText(0);
            enter_wall_mode(0, false);
            return true;
        case 0: {
            BBHPriceInfo price = calc_floor_tile_value(data);
            if (price.mPrice[0]) {
                if (data->mRemoveMode) {
                    price.mPrice[0] = -price.mPrice[0];
                    UISimulatorSupport::play_sound(0x590D3A50);
                } else {
                    UISimulatorSupport::play_sound(0xF0FF6936);
                }
                SetSimulatorFunds(GetSimulatorFunds() - price.mPrice[0]);
                mCanAfford = can_afford_selection();
                if (mBBH)
                    mBBH->SetCurrentPriceAndShaderID(0, 0);
            }
            return true;
        }
        case 6: {
            BBHPriceInfo price = calc_floor_tile_value(data);
            if (mBBH) {
                mBBH->SetCurrentPriceAndShaderID(&price, mShader);
                mBBH->SetSellingPigInline(price.mPrice[0] != 0);
            }
            return true;
        }
        case 7:
            launch_bbs();
            return true;
        case 9:
            if (mBBH) {
                mBBH->SetBBHModeInline(4);
                if (data->mPicked && *data->mPicked) {
                    mPrice = ((CatalogTile *)*data->mPicked)->mPrice;
                    mShader = (*data->mPicked)->mShaderId;
                }
            }
            return true;
        case 8:
            UISimulatorSupport::play_sound(0x048AE94F);
            UISimulatorSupport::set_interactor_to_null();
            if (mMode == 400)
                set_dialog_visible_shown(false);
            else
                OpenTools();
            return true;
        case 10:
            return on_undo();
        }
    }
    return false;
}

// The stock's own empty(), which the game calls out of line here.
bool IsStockEmpty(const eastl::vector<InteractorModule::InvStock, eastl::allocator> *stock); // 0x2C1358

BBHPriceInfo PCTTarget::calc_floor_tile_value(const InteractorModule::Interactor::CallbackData *callback)
{
    BBHPriceInfo price;
    InteractorModule::FloorPainter::CallbackData *data =
        (InteractorModule::FloorPainter::CallbackData *)callback;
    if (!data)
        return price;
    price.mToolSet = *(bool *)&data->mArmed;
    if (data->mRemoveMode && data->mStock && !IsStockEmpty(data->mStock)) {
        int total = 0;
        VECTOR<CatalogTile *> *floors = (VECTOR<CatalogTile *> *)_globals.mFloorSet;
        int count = floors->size();
        for (InteractorModule::InvStock *stock = data->mStock->mpBegin; stock != data->mStock->mpEnd; ++stock) {
            if (stock->mIndex < count) {
                CatalogTile *tile = (*floors)[stock->mIndex];
                if (tile && ((InteractorModule::FloorPaintShader *)tile)->mShaderId != mNoFloorShader) {
                    int tiles = stock->mCount;
                    total += tile->mPrice * tiles;
                    price.mPrice[1] += tiles;
                }
            }
        }
        price.mPrice[0] = (int)((f32)total * 1.0f);
    } else {
        price.mPrice[0] = data->mCount * mPrice;
        price.mPrice[1] = data->mCount;
        price.mPrice[2] = mPrice;
    }
    return price;
}

void PCTTarget::NotifyWantsFearsSystemOfPurchase(ObjSelector *selector)
{
}

// What the place tool reports: 0 placed, 4 left, 7 the catalog wanted, 8 backed out, 10 undo.
// After a placing the grab tool takes over where the cursor was; keeping the place tool for
// another of the same (`another`) is written but never asked for.
bool PCTTarget::PlaceModeCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    InteractorModule::PlaceManipulator::CallbackData *data =
        (InteractorModule::PlaceManipulator::CallbackData *)callback;
    switch (data->mState) {
    case 4:
        UISimulatorSupport::set_interactor_to_null();
        set_dialog_visible_shown(false);
        SetUIStatusText(0);
        UISimulatorSupport::play_sound(0x048AE94F);
        return true;
    case 0: {
        bool another = false;
        Globs::pHouse->ComputeAndStoreLotData();
        ObjSelector *selector = UISimulatorSupport::get_obj_selector(data->field_0x10);
        int price = UISimulatorSupport::get_price(selector);
        NotifyWantsFearsSystemOfPurchase(selector);
        if (_globals.mEnableFreeItems) {
            mCanAfford = true;
        } else {
            int funds = GetSimulatorFunds() - price;
            SetSimulatorFunds(funds);
            if (funds < price)
                another = false;
            mCanAfford = can_afford_selection();
        }
        UISimulatorSupport::play_sound(0x80E1A9CD);
        mFireMarshall.UpdateFireCode();
        if (another && !mFireMarshall.AllowPlacement())
            another = false;
        data->field_0xc = another;
        if (another)
            return true;
        if (mBBH)
            mBBH->SetCurrentPriceAndShaderID(0, 0);
        enter_tool_mode(PCT_OBJECT, true);
        return true;
    }
    case 7:
        launch_bbs();
        return true;
    case 8:
        UISimulatorSupport::play_sound(0x048AE94F);
        UISimulatorSupport::set_interactor_to_null();
        if (mMode == 100) {
            set_dialog_visible_shown(false);
        } else {
            mMode = 600;
            mTabs = (PCTTabInfo *)BB5TabInfoForTools;
            mTabCount = 10;
            launch_bbs();
        }
        return true;
    case 10:
        return on_undo();
    }
    return false;
}

// The same for a hut.
bool PCTTarget::HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    InteractorModule::HutPlaceManipulator::CallbackData *data =
        (InteractorModule::HutPlaceManipulator::CallbackData *)callback;
    switch (data->mState) {
    case 4:
        UISimulatorSupport::set_interactor_to_null();
        set_dialog_visible_shown(false);
        SetUIStatusText(0);
        UISimulatorSupport::play_sound(0x048AE94F);
        return true;
    case 0: {
        bool another = false;
        Globs::pHouse->ComputeAndStoreLotData();
        ObjSelector *selector = UISimulatorSupport::get_obj_selector(data->field_0x10);
        int price = UISimulatorSupport::get_price(selector);
        NotifyWantsFearsSystemOfPurchase(selector);
        if (_globals.mEnableFreeItems) {
            mCanAfford = true;
        } else {
            int funds = GetSimulatorFunds() - price;
            SetSimulatorFunds(funds);
            if (funds < price)
                another = false;
            mCanAfford = can_afford_selection();
        }
        UISimulatorSupport::play_sound(0x80E1A9CD);
        mFireMarshall.UpdateFireCode();
        if (another && !mFireMarshall.AllowPlacement())
            another = false;
        data->field_0xc = another;
        if (!another) {
            if (mBBH)
                mBBH->SetCurrentPriceAndShaderID(0, 0);
            enter_tool_mode(PCT_OBJECT, true);
        }
        return true;
    }
    case 7:
        launch_bbs();
        return true;
    case 8:
        UISimulatorSupport::play_sound(0x048AE94F);
        UISimulatorSupport::set_interactor_to_null();
        set_dialog_visible_shown(false);
        return true;
    case 10:
        return on_undo();
    }
    return false;
}

// Starts a kind of thing's removing tool (for objects the grab tool) with nothing in hand. The
// grab tool starts where the place tool's cursor is when asked to.
bool PCTTarget::enter_tool_mode(ePCTType type, bool atCursor)
{
    SetUIStatusText(0);
    mPrice = 0;
    mShader = 0;
    if (mBBH) {
        mBBH->ShowBuildBuyHUDInline();
        mBBH->SetCurrentPriceAndShaderID(0, 0);
        mBBH->SetSellingPigInline(false);
    }
    switch (type) {
    case PCT_OBJECT: {
        if (mBBH)
            mBBH->SetBBHModeInline(2);
        InteractorModule::GrabManipulator::GrabManipulatorParams params;
        params.mUserData = (int)this;
        params.mPlayer = 0;
        params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_GrabManipulatorCallback;
        params.mFireMarshall = (UISimulatorSupport::FireMarshall *)&mFireMarshall;
        if (atCursor) {
            InteractorModule::Interactor *interactor =
                InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 7);
            if (interactor) {
                params.mHasPos = 1;
                params.mPos = *interactor->GetPosOutOfLine();
            }
        }
        return InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    }
    case PCT_HUT:
        return enter_hut_mode(0, false);
    case PCT_FENCE:
        return enter_wall_mode(0, false);
    case PCT_WALLPAPER:
        return enter_wallpaper_mode(0, false);
    case PCT_FLOOR:
        return enter_floor_mode(0, false);
    case PCT_NONE:
        break;
    }
    return false;
}

// The tools undo by themselves; this brings the fire code, the lot's figures and the HUD up to
// date.
bool PCTTarget::on_undo()
{
    mFireMarshall.UpdateFireCode();
    if (Globs::pHouse)
        Globs::pHouse->ComputeAndStoreLotData();
    if (mBBH)
        mBBH->UpdateBuildBuyHUDInline();
    return true;
}

// What the player's hands are doing: 0 no tool, 1 the hand, 2 holding an object, 3 and 4 the
// fence tool, 5 and 6 the floor tool, 7 and 8 the wallpaper tool. The even ones are halfway
// through something, and Update leaves the button alone then.
int PCTTarget::get_interactor_state() const
{
    int state = 0;
    InteractorModule::InteractorManager *manager = InteractorModule::InteractorManager::GetSingleton();
    switch (manager->GetPlayerInteractorType(0)) {
    case -1:
    case 0:
    case 1:
    case 2:
    case 8:
        break;
    case 4: {
        InteractorModule::WallManipulator *tool =
            (InteractorModule::WallManipulator *)manager->GetPlayerInteractor(0, -1);
        if (!tool)
            return 0;
        state = 3;
        if (tool->IsAnchored() || tool->IsRoomPreview())
            state = 4;
        break;
    }
    case 5: {
        InteractorModule::WallPainter *tool =
            (InteractorModule::WallPainter *)manager->GetPlayerInteractor(0, -1);
        if (!tool)
            return 0;
        state = 7;
        if (tool->IsAnchored() || tool->IsRoomPreview())
            state = 8;
        break;
    }
    case 6: {
        InteractorModule::FloorPainter *tool =
            (InteractorModule::FloorPainter *)manager->GetPlayerInteractor(0, -1);
        if (!tool)
            return 0;
        state = 5;
        if (tool->IsInAnchorState() || tool->IsInFillState())
            state = 6;
        break;
    }
    case 3:
    case 7: {
        InteractorModule::ObjectManipulator *tool =
            (InteractorModule::ObjectManipulator *)manager->GetPlayerInteractor(0, -1);
        if (!tool)
            return 0;
        state = 1;
        if (tool->GetPlacementObject()->GetObjectInHand())
            state = 2;
        break;
    }
    }
    return state;
}

// Out of sight, build/buy either leaves (field_0xa0), goes back to placing, or opens the
// catalog; seen again, it takes the catalog's button filter off.
bool PCTTarget::on_PCT_SetVisible(bool visible)
{
    field_0xf8 = visible;
    if (visible) {
        mBBH->HideBuildBuyHUDInline();
        if (mBBSFilter) {
            popAptButtonFilter(mBBSFilter);
            mBBSFilter = 0;
        }
    } else if (field_0xa0) {
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
        return true;
    } else if (mPlacing) {
        mBBH->ShowBuildBuyHUDInline();
        u32 cell = mRow * 6 + mSelection;
        cCellInfo *info;
        if (cell >= mCellCount)
            info = 0;
        else
            info = &mCells[cell];
        return enter_place_mode(info);
    } else if (mTabCount == 1) {
        mMode = 0x258;
        mToolCell = m_SavedToolIndex;
        mTabs = (PCTTabInfo *)BB5TabInfoForTools;
        mTabCount = 10;
        launch_bbs();
    } else {
        mBBSFilter = pushAptButtonFilterALL("BBS");
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x30);
        if (mBBSCursorRef)
            CURTarget::Instance()->AddVisibilityRef(mBBSCursorRef, "Secondary PCT BBS add");
        CURTarget::Instance()->DelVisibilityRef(mCursorRef, "PCT - Push To Top");
    }
    return true;
}

// Wii: kUserDefined, the selector name of every Sim the player made.
#define USER_DEFINED "UserDefined"

// Wii's name: "last,first" in UTF-8.
static inline void get_person_selector_name(ObjSelector *selector, char *name)
{
    name[0] = 0;
    if (selector) {
        const BString2 &last = selector->GetUserLastName();
        UCS2ToUTF8((u16 *)last.c_str(), last.length(), name);
        name[last.length()] = ',';
        const BString2 &first = selector->GetUserName();
        u16 *text = (u16 *)first.c_str();
        int length = first.length();
        char *end = name + last.length();
        UCS2ToUTF8(text, length + 1, end + 1);
    }
}

int sort_selectors_by_selector_name(const void *a, const void *b)
{
    const PCTTarget::cCellInfo *first = (const PCTTarget::cCellInfo *)a;
    const PCTTarget::cCellInfo *second = (const PCTTarget::cCellInfo *)b;
    if (first == second)
        return 0;
    ObjSelector *selector1 = ((ObjSelector *)first->mData)->GetMasterSelector();
    ObjSelector *selector2 = ((ObjSelector *)second->mData)->GetMasterSelector();
    const char *name1 = selector1->GetName();
    const char *name2 = selector2->GetName();
    char person1[0x400];
    char person2[0x400];
    if (selector1->GetIsPerson() && strcmp(name1, USER_DEFINED) == 0) {
        get_person_selector_name(selector1, person1);
        name1 = person1;
    }
    if (selector2->GetIsPerson() && strcmp(name2, USER_DEFINED) == 0) {
        get_person_selector_name(selector2, person2);
        name2 = person2;
    }
    return stricmp(name1, name2);
}

bool IsStockEmpty(const eastl::vector<InteractorModule::InvStock, eastl::allocator> *stock)
{
    return stock->begin() == stock->end();
}
