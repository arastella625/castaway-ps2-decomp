// CTilePt's members are called here, not inlined.
#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/s2c/PCTTarget.h"
#include "engine/utility/EController.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "common/Vector.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/FloorPainter.h"
#include "game/interactor/GrabManipulator.h"
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/WallManipulator.h"
#include "game/interactor/WallPainter.h"
#include "game/simulator/core/UIDialogInline.h"
#include "game/simulator/core/cXObject.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/BBHTarget.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#ifdef NON_MATCHING // for the constructor
#include "game/EHouse.h"
#include "game/level/EResourceManager.h"
#include "engine/manager/EDatasetManager.h"
#include "game/CameraDirector.h"
#include "game/ui/targets/tsc6/HUTIO.h"
#include "engine/manager/EControllerManager.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/targets/s2c/H2DTargetInline.h"
#endif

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
extern const PCTTarget::PCTTabInfo BB5TabInfoForTools[10];   // 0x4CF078
extern const PCTTarget::PCTTabInfo BB5TabInfoForObjects[19]; // 0x4CED00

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

// The same for the floor tool. 5 goes round to the fences.
bool PCTTarget::FloorPainterCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    InteractorModule::FloorPainter::CallbackData *data =
        (InteractorModule::FloorPainter::CallbackData *)callback;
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

// type 1 opens the objects straight away; anything else opens the list of tools first.
// 22 of 1216 words differ, all from the stack frame: the game's is 16 bytes larger, in a slot nothing
// reads. The instructions and registers agree otherwise. Tried: a shared loop counter, the camera's
// parameters declared at the top, a temporary HUTIO, an extra local beside it, and loops around it.
// The empty loop after the HUTIO stands for something the game's code only shows as alignment.
#ifdef NON_MATCHING
PCTTarget::PCTTarget(ePCTMode type)
    : mItemNames("CAT_item%s", 25, 2), mMotiveNames("CAT_MotiveIcon%s", 4, 1), field_0x9c(type),
      field_0xa0(false), mSortMode(2), mSelectorCount(0), mSelectors(0), mTabs(0), mTabCount(0),
      mTab(0), mRow(0), mSelection(0), mCells(0), mCellCount(0), mShow2D(false), mShow3D(false),
      mPlacing(true), field_0xf8(true), field_0xfc(0), mCanAfford(false), mPrice(0), mShader(0),
      field_0x244(eastl::allocator()), mController(0), field_0x308(0), mMode(0x66), field_0x310(true), field_0x314(false),
      mCameraMode((ESimsCam::CameraMode)0), mCameraMinZoom(0.0f), mCameraMaxZoom(0.0f),
      mCameraMinTilt(0.0f), mCameraMaxTilt(0.0f), mToolCell(0), mBBSFilter(0), field_0x33c(true),
      field_0x340(true), mNoFloorShader(0), mBBSCursorRef(0)
{
    UI_OBJECT_FUNCTORS(PCTTarget);
    mBankName = "PCTTarget";
    UIObjectBaseInit();
    _gd.SetBuildBuyMode(true);
    if (_gd.IsAuthorMode()) {
        HUTIO hut;
        do {
        } while (0);
    }
    EResource *data = _datasetman.EResourceManager::AddRef(0x7830E480, 0, 0);
    if (data)
        data->DelRef();
    memset(mMotiveKinds, 0, sizeof(mMotiveKinds));
    memset(mMotiveValues, 0, sizeof(mMotiveValues));
    const char *house;
    if (_globals.mHouse)
        house = _globals.mHouse->GetHouseName();
    else
        house = "";
    mNoFloorShader = _globals.GetHouseGrassShaderId(house);
    UISimulatorSupport::ClearActionMenu();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    mController = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    mFilter = pushAptButtonFilterALL("PCTTarget");
    ObjectFolder *folder = GetObjectFolder();
    if (folder) {
        mSelectorCount = folder->CountSelectors();
        mSelectors = new ObjSelector *[mSelectorCount];
        ObjSelector *selector = 0;
        u32 i = 0;
        while ((selector = folder->GetNextSelector(selector)) != 0)
            mSelectors[i++] = selector;
    }
    InstallSetVariableCommand("tsc5_catalog_sections_ready");
    InstallSetVariableCommand("BBS_Hilite");
    InstallSetVariableCommand("BBS_Hit");
    InstallSetVariableCommand("BBS_Cancel");
    InstallGetVariableCommand("BBS_exists");
    InstallGetVariableCommand("BBS_iniSelect");
    InstallGetVariableCommand("BBS_config");
    InstallGetVariableCommand("BBS_horiz");
    InstallGetVariableCommand("BBS_noTitle");
    InstallGetLocalizableCommand("BBS_title");
    InstallGetLocalizableCommand("BBS_section0");
    InstallGetLocalizableCommand("BBS_section1");
    InstallGetLocalizableCommand("BBS_section");
    InstallAudio("CAT_SND_TAB_CHNG", 0x93914889);
    InstallAudio("CAT_SND_BROWSE", 0x64AC15);
    InstallAudio("CAT_SND_SEL", 0x374BDCEA);
    InstallAudio("CAT_SND_CANCEL", 0x2AAFF358);
    InstallGetVariableCommand("CAT_exists");
    InstallGetVariableCommand("CAT_GetInitialTab");
    InstallGetVariableCommand("CAT_GetTabCount");
    InstallGetVariableCommand("CAT_HiliteMoney");
    InstallGetVariableCommand("CAT_HilitePoints");
    InstallGetVariableCommand("CAT_ImageRotation");
    InstallGetVariableCommand("CAT_InitVisible");
    InstallGetVariableCommand("CAT_ItemCount");
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand("CAT_MotiveBoxCount");
    InstallGetVariableCommand("CAT_SelectedCell");
    InstallGetVariableCommand("CAT_SelectedTab");
    InstallGetVariableCommand("CAT_ShowObjDisp2D");
    InstallGetVariableCommand("CAT_ShowObjDisp3D");
    InstallGetVariableCommand("CAT_UseFirstInfoLine");
    InstallGetVariableCommand("CAT_UseSecondInfoLine");
    InstallGetVariableCommand("CAT_UseGridBuyAni");
    InstallGetVariableCommand("CAT_UseMotiveText0");
    InstallGetVariableCommand("CAT_UseMotiveText1");
    InstallGetVariableCommand("CAT_UseMotiveText2");
    InstallGetVariableCommand("CAT_UseMotiveText3");
    InstallGetVariableCommand("CAT_FlowForward");
    InstallGetVariableCommand("BBS_OpenAsChild");
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");
    InstallSetVariableCommand("CAT_Accept");
    InstallSetVariableCommand("CAT_Cancel");
    InstallSetVariableCommand("CAT_CurrTab");
    InstallSetVariableCommand("CAT_HideCallback");
    InstallSetVariableCommand("CAT_Pause");
    InstallSetVariableCommand("CAT_ShowCallback");
    InstallSetVariableCommand("CAT_ShowHelp");
    InstallSetVariableCommand("CAT_TabsReady");
    InstallSetVariableCommand("CAT_Hi");
    InstallSetVariableCommand("CAT_ScrollCB");
    InstallSetVariableCommand("CAT_ShadMax");
    InstallSetVariableCommand("CAT_ShadToItem");
    InstallGetLocalizableCommand("CAT_Money");
    InstallGetLocalizableCommand("CAT_MotiveValue0");
    InstallGetLocalizableCommand("CAT_MotiveValue1");
    InstallGetLocalizableCommand("CAT_MotiveValue2");
    InstallGetLocalizableCommand("CAT_MotiveValue3");
    InstallGetLocalizableCommand("CAT_ObjDescription");
    InstallGetLocalizableCommand("CAT_ObjInfo1");
    InstallGetLocalizableCommand("CAT_ObjInfo2");
    InstallGetLocalizableCommand("CAT_ObjName");
    InstallGetLocalizableCommand("CAT_ObjPrice");
    InstallGetLocalizableCommand("CAT_Points");
    InstallGetLocalizableCommand("CAT_ScreenTitle");
    InstallGetLocalizableCommand("CAT_TabName");
    for (u32 i = 0; i < mItemNames.Size(); i++)
        Install2DObject(mItemNames.GetString(i), 0x9F93FF74, 0);
    Install2DObject("CAT_ObjDisp2D", 0x9F93FF74, 0);
    for (u32 i = 0; i < mMotiveNames.Size(); i++)
        Install2DObject(mMotiveNames.GetString(i), 0x9F93FF74, 0);
    Install2DObject("CAT_TitleIcon", 0x679C2F42, 0);
    mTabCount = 19;
    mTabs = (PCTTabInfo *)BB5TabInfoForObjects;
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x47);
    mBBH = new BBHTarget(false);
    Install2DObject("BBS_titleIcn", 0x679C2F42, 0);
    switch (field_0x9c) {
    case 1:
        field_0xf8 = false;
        mMode = 100;
        mToolCell = m_SavedObjectTabIndex;
        mTabCount = 19;
        mTabs = (PCTTabInfo *)BB5TabInfoForObjects;
        launch_bbs();
        break;
    case 0:
    default:
        field_0xf8 = false;
        mMode = 600;
        mToolCell = m_SavedToolIndex;
        mBBSFilter = pushAptButtonFilterALL("BBS");
        mTabs = (PCTTabInfo *)BB5TabInfoForTools;
        mTabCount = 10;
        install_bbs_icons(BB5TabInfoForTools, 10);
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x30);
        CURTarget::Instance()->DelVisibilityRef(mCursorRef, "PCTTarget BBS");
        break;
    }
    ESimsCam *camera = _gd.GetPlayerCamera();
    if (camera) {
        mCameraMode = camera->GetMode();
        f32 zoom = camera->GetZoom();
        SimsCameraParameters *params = camera->mParams;
        mCameraZoom = zoom;
        mCameraTilt = camera->GetTilt();
        mCameraMinZoom = params->mMinZoom;
        mCameraMaxZoom = params->mMaxZoom;
        mCameraMinTilt = params->mMinTilt;
        mCameraMaxTilt = params->mMaxTilt;
        params->mMinZoom = 8.0f;
        params->mMaxZoom = 20.0f;
        params->mMinTilt = 20.0f;
        params->mMaxTilt = 60.0f;
        if (camera->GetZoom() < params->mMinZoom)
            camera->SetZoom(params->mMinZoom);
        else if (camera->GetZoom() > params->mMaxZoom)
            camera->SetZoom(params->mMaxZoom);
        if (camera->GetTilt() < params->mMinTilt)
            camera->mTilt = params->mMinTilt;
        else if (camera->GetTilt() > params->mMaxTilt)
            camera->mTilt = params->mMaxTilt;
    }
    if (InteractorModule::IsCameraDirectorInControl()) {
        if (_globals.mCameraDirector)
            _globals.mCameraDirector->ReleaseCurrentCamera();
    }
    if (_gd.mHud)
        IncPauseInline(false);
}
#endif

PCTTarget::~PCTTarget()
{
    UIObjectBaseClean();
    _gd.mBuildBuyMode = false;
    mFireMarshall.EnforceFireCode();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x47);
    delete[] mSelectors;
    mSelectors = 0;
    delete[] mCells;
    mCells = 0;
    delete mBBH;
    mBBH = 0;
    if (mFilter) {
        popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    if (mBBSCursorRef)
        CURTarget::Instance()->AddVisibilityRef(mBBSCursorRef, "Secondary PCT BBS add from ~");
    _gd.SetBuildBuyPlayer(-1);
    InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy();
    ESimsCam *camera = _gd.mPlayer.GetCamera();
    if (camera) {
        SimsCameraParameters *params = camera->mParams;
        params->mMinZoom = mCameraMinZoom;
        params->mMaxZoom = mCameraMaxZoom;
        params->mMinTilt = mCameraMinTilt;
        params->mMaxTilt = mCameraMaxTilt;
        camera->SetMode(mCameraMode);
        camera->SetZoom(mCameraZoom);
        camera->mTilt = mCameraTilt;
        camera->CenterOnSelectedSim();
    }
    if (_gd.mHud)
        H2DTarget::ReleasePause(false);
}

// BBS_ names are the tool list's, the CAT_ ones the catalog's. BBS_Hilite is "column_row",
// twelve rows to a column, and each mode keeps its own last place.
void PCTTarget::SetVariable(const char *name, const char *value)
{
    int number;
    if (varcmp("CAT_Accept", name)) {
        if (!field_0xa0) {
            if (!on_PCT_EnterPlaceMode())
                UISimulatorSupport::play_sound(0x3804219F);
        }
    } else if (varcmp("CAT_Cancel", name)) {
        field_0x33c = false;
        mPlacing = false;
        set_dialog_visible(false, false, false);
    } else if (varcmp("CAT_CurrTab", name)) {
    } else if (varcmp("CAT_ShowCallback", name)) {
        on_PCT_SetVisible(true);
    } else if (varcmp("CAT_HideCallback", name)) {
        on_PCT_SetVisible(false);
    } else if (varcmp("CAT_Pause", name)) {
    } else if (varcmp("CAT_ShowHelp", name)) {
        if (!field_0xa0) {
            number = 0;
            if (Sscanf(value, "%d", &number) == 1)
                on_PCT_ShowHelp(number);
        }
    } else if (varcmp("CAT_TabsReady", name)) {
    } else if (varcmp("CAT_Hi", name)) {
        if (!field_0xa0) {
            number = 0;
            if (Sscanf(value, "%d", &number) == 1) {
                mSelection = number;
                on_selection_changed();
            }
        }
    } else if (varcmp("CAT_ScrollCB", name)) {
    } else if (varcmp("CAT_ShadMax", name)) {
    } else if (varcmp("CAT_ShadToItem", name)) {
        int slot = -1;
        int item = -1;
        int count = Sscanf(value, "%d,%d", &slot, &item);
        u32 shader = 0x9F93FF74;
        if (count == 2 && slot >= 0) {
            if ((u32)item < mCellCount) {
                cCellInfo *cell = &mCells[item];
                if (cell)
                    shader = cell->mIconShader;
            }
            Install2DObject(mItemNames.GetString(slot), shader, 0);
        }
    } else if (varcmp("tsc5_catalog_sections_ready", name)) {
        install_bbs_icons(mTabs, mTabCount);
    } else if (varcmp("BBS_Hilite", name)) {
        mSelection = 0;
        mRow = 0;
        UISimulatorSupport::play_sound(0x64AC15);
        int column = 0;
        int row = 0;
        if (Sscanf(value, "%d_%d", &column, &row) == 2) {
            mToolCell = 0;
            if (column == 1)
                mToolCell = 12;
            mToolCell += row;
            switch (mMode) {
            case 600:
                m_SavedToolIndex = mToolCell;
                break;
            case 100:
                m_SavedObjectTabIndex = mToolCell;
                break;
            case 300:
                m_SavedPaperTabIndex = mToolCell;
                break;
            case 400:
                m_SavedFloorTabIndex = mToolCell;
                break;
            case 700:
                m_SavedHutTabIndex = mToolCell;
                break;
            }
        }
    } else if (varcmp("BBS_Hit", name)) {
        UISimulatorSupport::play_sound(0x374BDCEA);
        field_0x33c = true;
        if (mMode == 600) {
            if (mTabs && (u32)mToolCell < mTabCount) {
                PCTTabInfo *tab = &mTabs[mToolCell];
                _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x30);
                CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PCTTarget BBS");
                popAptButtonFilter(mBBSFilter);
                mBBSFilter = 0;
                mMode = tab->mCategory;
                if (mMode == 200)
                    Install2DObject("CAT_TitleIcon", tab->mIconShader, 0);
                onToolMenuItemSelected(tab->mCategory);
            }
        } else {
            mTab = mToolCell;
            if (mTab >= mTabCount)
                mTab = 0;
            Install2DObject("CAT_TitleIcon", mTabs[mTab].mIconShader, 0);
            on_tab_changed();
            _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x30);
            CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PCTTarget BBS");
            UISimulatorSupport::set_interactor_to_null();
            set_dialog_visible(true, field_0x310, true);
        }
    } else if (varcmp("BBS_Cancel", name)) {
        field_0x33c = false;
        UISimulatorSupport::play_sound(0x48AE94F);
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x30);
        popAptButtonFilter(mBBSFilter);
        mBBSFilter = 0;
        CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PCTTarget BBS");
        if (mMode == 600 || (field_0x9c == 1 && mMode == 100))
            exit_build_buy();
        else
            OpenTools();
    }
}

// The values GetVariable copies; as arrays, not literals, strcpy stays a call.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sMinusOne[] = "-1";

int PCTTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    if (!result)
        return 0;
    result[0] = 0;
    if (varcmp("CAT_exists", name)) {
        strcpy(result, sLoaded);
    } else if (varcmp("CAT_GetTabCount", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_GetInitialTab", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_HiliteMoney", name)) {
        strcpy(result, sOne);
    } else if (varcmp("CAT_ImageRotation", name)) {
        if (mTab < mTabCount) {
            PCTTabInfo *tab = &mTabs[mTab];
            if (tab) {
                int rotation = tab->mType == PCT_WALLPAPER ? 3 : 0;
                Sprintf(result, "%d", rotation);
            }
        }
    } else if (varcmp("CAT_HilitePoints", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_InitVisible", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_ShowGrab", name)) {
        // Wii: ObjectModule::IsBuyAndBuildDisabled, inlined on PS2.
        if (GetObjectModule()->mModeBlockers.size())
            strcpy(result, sZero);
        else
            strcpy(result, sOne);
    } else if (varcmp("CAT_ItemCount", name)) {
        strcpy(result, sMinusOne);
    } else if (varcmp("CAT_SelectedCell", name)) {
        // BUG: a row is six cells everywhere else.
        Sprintf(result, "%d", mRow * 4 + mSelection);
    } else if (varcmp("CAT_SelectedTab", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_ShowObjDisp2D", name)) {
        Sprintf(result, "%d", mShow2D ? 1 : 0);
    } else if (varcmp("CAT_ShowObjDisp3D", name)) {
        Sprintf(result, "%d", mShow3D ? 1 : 0);
    } else if (varcmp("CAT_UseFirstInfoLine", name)) {
        strcpy(result, sOne);
    } else if (varcmp("CAT_UseSecondInfoLine", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_UseGridBuyAni", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_MotiveBoxCount", name)) {
        int count;
        for (count = 0; count < 4; count++) {
            if (!mMotiveValues[count])
                break;
        }
        Sprintf(result, "%d", count);
    } else if (varcmp("CAT_UseMotiveText0", name)) {
        strcpy(result, UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[0]) ? sZero : sOne);
    } else if (varcmp("CAT_UseMotiveText1", name)) {
        strcpy(result, UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[1]) ? sZero : sOne);
    } else if (varcmp("CAT_UseMotiveText2", name)) {
        strcpy(result, UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[2]) ? sZero : sOne);
    } else if (varcmp("CAT_UseMotiveText3", name)) {
        strcpy(result, UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[3]) ? sZero : sOne);
    } else if (varcmp("CAT_TotInv", name)) {
        Sprintf(result, "%d", mCellCount);
    } else if (varcmp("CAT_NewInv", name)) {
    } else if (varcmp("CAT_UnavInv", name)) {
    } else if (varcmp("CAT_FlowForward", name)) {
        strcpy(result, field_0x340 ? sOne : sZero);
    } else if (varcmp("BBS_exists", name)) {
        strcpy(result, sLoaded);
    } else if (varcmp("BBS_config", name)) {
        if (mMode == 102 || mMode == 100)
            Sprintf(result, "%d,%d", 12, 7);
        else
            Sprintf(result, "%d", mTabCount);
    } else if (varcmp("BBS_horiz", name)) {
        strcpy(result, sZero);
    } else if (varcmp("BBS_iniSelect", name)) {
        if (mMode == 102 || mMode == 100) {
            if (mToolCell < 12)
                Sprintf(result, "%d_%02d", 0, mToolCell);
            else
                Sprintf(result, "%d_%02d", 1, mToolCell - 12);
        } else {
            Sprintf(result, "%d_%02d", 0, mToolCell);
        }
    } else if (varcmp("BBS_noTitle", name)) {
        strcpy(result, mMode == 100 ? sZero : sOne);
    } else if (varcmp("BBS_OpenAsChild", name)) {
        strcpy(result, field_0x33c ? sOne : sZero);
    }
    strlen(result);
    return (int)result;
}

int PCTTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (varcmp("CAT_Money", name)) {
        makeMoneyString(GetSimulatorFunds(), text, false);
    } else if (varcmp("CAT_MotiveValue0", name)) {
        if (!get_motive_rating_value(0, text))
            return 0;
    } else if (varcmp("CAT_MotiveValue1", name)) {
        if (!get_motive_rating_value(1, text))
            return 0;
    } else if (varcmp("CAT_MotiveValue2", name)) {
        if (!get_motive_rating_value(2, text))
            return 0;
    } else if (varcmp("CAT_MotiveValue3", name)) {
        if (!get_motive_rating_value(3, text))
            return 0;
    } else if (varcmp("CAT_ObjDescription", name)) {
        cCellInfo *cell = get_cell_info_at_gridindex(mSelection);
        if (!cell)
            return 0;
        if (cell->mDisabled && cell->mType == PCT_OBJECT) {
            s16 *definition = UISimulatorSupport::get_definition((ObjSelector *)cell->mData);
            if (!definition)
                return 0;
            u16 points[0x40];
            ewcscpy(points, UISimulatorSupport::COLOR_RedText);
            makeMoneyString(definition[6] * 100, points + ewcslen(UISimulatorSupport::COLOR_RedText),
                            false);
            UIDB::UIDBSetString("unlock_aspiration_points", points);
            const u16 *string = _globals.GetPDAString("cat_locked_msg");
            if (!string)
                return 0;
            ewcscpy(text, string);
        } else if (cell->mType == PCT_OBJECT) {
            UISimulatorSupport::get_desc((ObjSelector *)cell->mData, text);
        } else if (cell->mType == PCT_HUT) {
            UISimulatorSupport::get_desc((ObjSelector *)cell->mData, text);
        }
    } else if (varcmp("CAT_ObjInfo1", name)) {
        cCellInfo *cell = get_cell_info_at_gridindex(mSelection);
        if (!cell)
            return 0;
        int price = cell->GetPriceInline();
        UISimulatorSupport::MakeCatalogPriceMoneyString(text, price, GetSimulatorFunds() < price);
    } else if (varcmp("CAT_ObjInfo2", name)) {
    } else if (varcmp("CAT_ObjName", name)) {
        cCellInfo *cell = get_cell_info_at_gridindex(mSelection);
        if (!cell)
            return 0;
        if (_globals.mShowSelectorNames && cell->mType == PCT_OBJECT) {
            ObjSelector *selector = (ObjSelector *)cell->mData;
            const char *selectorName = selector->GetName();
            if (!selectorName)
                selectorName = "";
            char person[0x400];
            if (selector->GetIsPerson() && strcmp(selectorName, USER_DEFINED) == 0) {
                get_person_selector_name((ObjSelector *)cell->mData, person);
                selectorName = person;
            }
            UTF8ToUCS2((char *)selectorName, strlen(selectorName) + 1, text);
        } else if (_globals.mShowSelectorNames &&
                   (cell->mType == PCT_WALLPAPER || cell->mType == PCT_FLOOR)) {
            cell->GetName(text);
            int length = ewcslen(text);
            text[length++] = ' ';
            makeNumberString(cell->mID, &text[length]);
        } else {
            if (!cell->GetName(text))
                return 0;
        }
    } else if (varcmp("CAT_ObjPrice", name)) {
    } else if (varcmp("CAT_Points", name)) {
        makeMoneyString(GetSimPetPoints(), text, false);
    } else if (varcmp("CAT_ScreenTitle", name)) {
        if (!mTabs)
            return 0;
        PCTTabInfo *tab = &mTabs[mToolCell];
        if (!tab)
            return 0;
        const u16 *string = _globals.GetPDAString(tab->mTitle);
        if (!string)
            return 0;
        ewcscpy(text, string);
    } else if (varcmp("CAT_TabName", name)) {
        return 0;
    } else if (varcmp("BBS_title", name)) {
        const u16 *string;
        switch (mMode) {
        case 600:
            string = _globals.GetPDAString("main_buildbuy");
            break;
        case 100:
            string = _globals.GetPDAString("catalog_objects");
            break;
        case 700:
            string = _globals.GetPDAString("cat_tab_huts");
            break;
        case 300:
            string = _globals.GetPDAString("cat_tab_wallpaper");
            break;
        case 400:
            string = _globals.GetPDAString("cat_tab_floors");
            break;
        default:
            string = _globals.GetPDAString("header_catalog_buildbuy");
            break;
        }
        if (!string)
            return 0;
        ewcscpy(text, string);
    } else if (varcmp("BBS_section0", name)) {
        const u16 *string = _globals.GetPDAString("main_catalog_buy");
        if (!string)
            return 0;
        ewcscpy(text, string);
    } else if (varcmp("BBS_section1", name)) {
        const u16 *string = _globals.GetPDAString("main_catalog_build");
        if (!string)
            return 0;
        ewcscpy(text, string);
    } else if (varcmp("BBS_section", name)) {
        if (!mTabs)
            return 0;
        PCTTabInfo *tab = &mTabs[mToolCell];
        if (!tab)
            return 0;
        const u16 *string = _globals.GetPDAString(tab->mTitle);
        if (!string)
            return 0;
        ewcscpy(text, string);
    } else {
        return 0;
    }
    ewcslen(text);
    doUIQDStringSubstitution(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}

// Wii's names, as BB5TabInfoForTools: the tabs of each list.
extern const PCTTarget::PCTTabInfo BB5TabInfoForHutObjects[1]; // 0x4CEE80
extern const PCTTarget::PCTTabInfo BB5TabInfoForWalls[1];    // 0x4CEEA8
extern const PCTTarget::PCTTabInfo BB5TabInfoForWallpaper[5]; // 0x4CEF40
extern const PCTTarget::PCTTabInfo BB5TabInfoForFloors[4];   // 0x4CF010

// The hundreds open a list or the grid; one more is the tool that takes the same thing away.
bool PCTTarget::onToolMenuItemSelected(int mode)
{
    bool entered = false;
    mTabs = 0;
    mTabCount = 0;
    m_SavedToolIndex = mToolCell;
    switch (mode) {
    case 100:
        mTabs = (PCTTabInfo *)BB5TabInfoForObjects;
        mToolCell = m_SavedObjectTabIndex;
        mTabCount = 19;
        entered = launch_bbs();
        break;
    case 102:
        mTabs = (PCTTabInfo *)BB5TabInfoForObjects;
        mTabCount = 19;
        entered = enter_tool_mode(PCT_OBJECT, false);
        break;
    case 700:
        mTabCount = 1;
        mTabs = (PCTTabInfo *)BB5TabInfoForHutObjects;
        mToolCell = 0;
        mTab = 0;
        on_tab_changedInline();
        UISimulatorSupport::set_interactor_to_null();
        set_dialog_visible_shown(true);
        entered = true;
        break;
    case 200:
        mTabCount = 1;
        mTabs = (PCTTabInfo *)BB5TabInfoForWalls;
        mToolCell = 0;
        mTab = 0;
        on_tab_changedInline();
        UISimulatorSupport::set_interactor_to_null();
        set_dialog_visible_shown(true);
        entered = true;
        break;
    case 201:
        entered = enter_tool_mode(PCT_FENCE, false);
        break;
    case 300:
        mTabs = (PCTTabInfo *)BB5TabInfoForWallpaper;
        mToolCell = m_SavedPaperTabIndex;
        mTabCount = 5;
        entered = launch_bbs();
        break;
    case 301:
        entered = enter_tool_mode(PCT_WALLPAPER, false);
        break;
    case 400:
        mTabs = (PCTTabInfo *)BB5TabInfoForFloors;
        mToolCell = m_SavedFloorTabIndex;
        mTabCount = 4;
        entered = launch_bbs();
        break;
    case 401:
        entered = enter_tool_mode(PCT_FLOOR, false);
        break;
    }
    if (!entered)
        UISimulatorSupport::play_sound(0x3804219F);
    return entered;
}

// Wii's names, here to filter_floor: what a tab of the catalog lists. A place in a house is not
// listed on its own, and neither is the floor numbered 0, which is no floor.
static inline bool filter_object(const PCTTarget::PCTTabInfo *tab, ObjSelector *selector)
{
    if (!selector || selector->GetIsMultiTileSubObject())
        return false;
    s16 *definition = UISimulatorSupport::get_definition(selector);
    if (!definition)
        return false;
    if (definition[0x45] != tab->mCategory)
        return false;
    if (tab->mSubcategories && (definition[0x28] & tab->mSubcategories) == 0)
        return false;
    return true;
}

static inline bool filter_wallpaper(int category, CatalogTile *tile)
{
    if (!tile)
        return false;
    if (tile->mTab != category)
        return false;
    return tile->mListed != 0;
}

static inline bool filter_floor(int index, u32 noFloorShader, int category, FloorCatalogTile *tile)
{
    if (!tile)
        return false;
    if (index == 0)
        return false;
    if (tile->mIconShader == noFloorShader)
        return false;
    if (tile->mTab != category)
        return false;
    return tile->mListed != 0;
}

bool PCTTarget::on_tab_changed_objects(ePCTType type)
{
    const PCTTabInfo *tab = &mTabs[mTab];
    if (!tab)
        return false;
    u32 i;
    for (i = 0; i < mSelectorCount; i++) {
        if (filter_object(tab, mSelectors[i]))
            mCellCount++;
    }
    if (mCellCount == 0)
        return true;
    u32 cell = 0;
    mCells = new cCellInfo[mCellCount];
    for (i = 0; i < mSelectorCount && cell < mCellCount; i++) {
        if (filter_object(tab, mSelectors[i])) {
            mCells[cell++].Init(mSelectors[i], type);
        }
    }
    int (*compare)(const void *, const void *) = 0;
    switch (mSortMode) {
    case 1:
        if (_globals.mShowSelectorNames)
            compare = sort_selectors_by_selector_name;
        else
            compare = sort_selectors_by_name;
        break;
    case 2:
        compare = sort_cellinfo_by_cost;
        break;
    }
    if (compare)
        qsort(mCells, mCellCount, sizeof(cCellInfo), compare);
    return true;
}

// The first cell is fence 1 and stays first; the rest are the fence list, sorted.
bool PCTTarget::on_tab_changed_wall()
{
    VECTOR<FenceData *> *fences = GetFenceSet();
    mCellCount = fences->size() + 1;
    mCells = new cCellInfo[mCellCount];
    mCells[0].Init(1, UISimulatorSupport::GetFenceDataFromWallStyle(1));
    int cell = 1;
    for (FenceData **fence = fences->begin(); fence != fences->end(); fence++) {
        FenceData *data = *fence;
        if (data) {
            mCells[cell].Init(data->mID, data);
            cell++;
        }
    }
    int (*compare)(const void *, const void *) = 0;
    switch (mSortMode) {
    case 1:
        compare = sort_walls_by_name;
        break;
    case 2:
        compare = sort_cellinfo_by_cost;
        break;
    }
    if (compare)
        qsort(&mCells[1], mCellCount - 1, sizeof(cCellInfo), compare);
    return true;
}

bool PCTTarget::on_tab_changed_wallpaper()
{
    const PCTTabInfo *tab = &mTabs[mTab];
    if (!tab)
        return false;
    VECTOR<CatalogTile *> *tiles = GetWallSet();
    mCellCount = 0;
    int index = 0;
    CatalogTile **tile;
    for (tile = tiles->begin(); tile != tiles->end(); tile++, index++) {
        if (filter_wallpaper(tab->mCategory, *tile))
            mCellCount++;
    }
    if (mCellCount == 0)
        return true;
    mCells = new cCellInfo[mCellCount];
    index = 0;
    u32 cell = 0;
    for (tile = tiles->begin(); tile != tiles->end() && cell < mCellCount; tile++, index++) {
        if (filter_wallpaper(tab->mCategory, *tile)) {
            mCells[cell].Init(index, *tile);
            cell++;
        }
    }
    int (*compare)(const void *, const void *) = 0;
    switch (mSortMode) {
    case 1:
        compare = sort_wallpaper_by_name;
        break;
    case 2:
        compare = sort_wallpaper_by_cost;
        break;
    }
    if (compare)
        qsort(mCells, mCellCount, sizeof(cCellInfo), compare);
    return true;
}

bool PCTTarget::on_tab_changed_floor()
{
    const PCTTabInfo *tab = &mTabs[mTab];
    if (!tab)
        return false;
    VECTOR<FloorCatalogTile *> *tiles = (VECTOR<FloorCatalogTile *> *)_globals.mFloorSet;
    mCellCount = 0;
    int index = 0;
    FloorCatalogTile **tile;
    for (tile = tiles->begin(); tile != tiles->end(); tile++, index++) {
        if (filter_floor(index, mNoFloorShader, tab->mCategory, *tile))
            mCellCount++;
    }
    if (mCellCount == 0)
        return true;
    mCells = new cCellInfo[mCellCount];
    u32 cell = 0;
    index = 0;
    for (tile = tiles->begin(); tile != tiles->end() && cell < mCellCount; tile++, index++) {
        if (filter_floor(index, mNoFloorShader, tab->mCategory, *tile)) {
            mCells[cell].Init(index, *tile);
            cell++;
        }
    }
    int (*compare)(const void *, const void *) = 0;
    switch (mSortMode) {
    case 1:
        compare = sort_floors_by_name;
        break;
    case 2:
        compare = sort_floors_by_cost;
        break;
    }
    if (compare)
        qsort(mCells, mCellCount, sizeof(cCellInfo), compare);
    return true;
}

typedef eastl::multimap<int, int, eastl::greater<int>, eastl::allocator> RatingMap;

// The game's copy is out of line, at 0x2C1308.
template <>
eastl::rbtree_iterator<RatingMap::value_type, const RatingMap::value_type *, const RatingMap::value_type &>::
rbtree_iterator(const RatingMap::iterator &other);

// Wii's name. The four best ratings of the selected object, and what each is of.
bool PCTTarget::calc_motive_ratings()
{
    memset(mMotiveKinds, 0, sizeof(mMotiveKinds));
    memset(mMotiveValues, 0, sizeof(mMotiveValues));
    u32 index = mRow * 6 + mSelection;
    if (index >= mCellCount)
        return false;
    cCellInfo *cell = &mCells[index];
    if (cell == 0)
        return false;
    if (cell->mType != PCT_OBJECT)
        return false;
    ObjSelector *selector = (ObjSelector *)cell->mData;
    if (selector == 0)
        return false;
    selector = selector->GetMasterSelector();
    if (selector == 0)
        return false;
    RatingMap ratings;
    int i;
    for (i = 0; i < 18; i++) {
        int rating = selector->GetCatalogRating(i);
        if (UISimulatorSupport::IsSkillCatalogRating(i) && rating)
            rating = 99;
        ratings.insert(eastl::pair<const int, int>(rating, i));
    }
    int count = ratings.size() > 3 ? 4 : ratings.size();
    RatingMap::const_iterator it = ratings.begin();
    for (i = 0; i < count; i++) {
        mMotiveKinds[i] = (*it).second;
        mMotiveValues[i] = (*it).first;
        ++it;
    }
    return true;
}

#ifdef NON_MATCHING
// Every word matches. Parked because it holds the constant of a pointer to a member function, which
// the rebuild accepts only by an exception.
// What the grab tool reports: nothing in hand (0 and 1), an object to sell or delete (2), one
// picked up (3), and the ways out.
bool PCTTarget::GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData *callback)
{
    InteractorModule::GrabManipulator::CallbackData *data =
        (InteractorModule::GrabManipulator::CallbackData *)callback;
    switch (data->mState) {
    case 4:
        UISimulatorSupport::set_interactor_to_null();
        set_dialog_visible_shown(false);
        SetUIStatusText(0);
        UISimulatorSupport::play_sound(0x048AE94F);
        return true;
    case 1:
        if (mBBH) {
            mBBH->SetBBHModeInline(2);
            mBBH->SetCurrentPriceAndShaderID(0, 0);
            mBBH->SetSellingPigInline(false);
        }
        SetUIStatusText(0);
        return true;
    case 0:
        Globs::pHouse->ComputeAndStoreLotData();
        if (mBBH) {
            mBBH->SetBBHModeInline(2);
            mBBH->SetCurrentPriceAndShaderID(0, 0);
            mBBH->SetSellingPigInline(false);
        }
        if (data->field_0xc) {
            if (!_globals.mEnableFreeItems) {
                NotifyWantsFearsSystemOfPurchase(data->mObject->GetSelector());
                int price = UISimulatorSupport::get_price(data->mObject->GetSelector());
                SetSimulatorFunds(GetSimulatorFunds() - price);
            }
            UISimulatorSupport::play_sound(0x80E1A9CD);
        } else {
            UISimulatorSupport::play_sound(0x80E1A9CD);
        }
        SetUIStatusText(0);
        return true;
    case 3:
        PickedUpObject(data->mObject, data->field_0xc);
        return true;
    case 2: {
        cXObject *object = data->mObject;
        if (object) {
            bool sell = object->GetWasPlacedByPlayer();
            if (_globals.mEnableFreeItems)
                sell = true;
            mDialog.field_0xc = 1;
            mDialog.field_0x14 = 0;
            if (sell) {
                mDialog.mNumButtons = 3;
                mDialog.field_0x4 = 2;
                mDialog.field_0x30 = _globals.GetPDAString("cat_sell_dialog_title");
                mDialog.field_0x2c = _globals.GetPDAString("cat_sell_dialog_body");
                mDialog.field_0x34 = _globals.GetNewUIString("yes", 0);
                mDialog.field_0x38 = _globals.GetNewUIString("dlg_add_to_inventory", 0);
                mDialog.field_0x3c = _globals.GetNewUIString("no", 0);
                mDialog.mSelectionFunctor =
                    makeFunctor((CBFunctor1<int> *)0, *this, &PCTTarget::sell_dialog_selection_callback);
                mDialog.mZeroInputFunctor =
                    makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::ZeroInputCallback);
                mDialog.mClosedFunctor =
                    makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::DialogClosedCallback);
            } else {
                mDialog.mNumButtons = 2;
                mDialog.field_0x4 = 1;
                mDialog.field_0x30 = _globals.GetPDAString("inv_add_reject_delete_title");
                mDialog.field_0x2c = _globals.GetPDAString("inv_add_reject_delete_query");
                mDialog.field_0x34 = _globals.GetNewUIString("yes", 0);
                mDialog.field_0x38 = _globals.GetNewUIString("no", 0);
                mDialog.mSelectionFunctor =
                    makeFunctor((CBFunctor1<int> *)0, *this, &PCTTarget::delete_dialog_selection_callback);
                mDialog.mZeroInputFunctor =
                    makeFunctor((CBFunctor0 *)0, *this, &PCTTarget::ZeroInputCallback);
                mDialog.mClosedFunctor =
                    makeFunctor((CBFunctor0 *)0, *this, &PCTTarget::DialogClosedCallback);
            }
            field_0xfc = 1;
            _globals.mG2D->SpawnDialog(&mDialog);
        }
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
#endif
