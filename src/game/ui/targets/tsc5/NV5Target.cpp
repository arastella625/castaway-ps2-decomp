#include "game/ui/targets/tsc5/NV5Target.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/simulator/core/ObjectModule.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/interactor/GrabManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/BBHTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenuInline.h"

// Each mode's tabs, in the order the screen shows them (-1 ends a short list), and their
// number. Names ours.
extern int gInventoryTabCounts[4]; // 0x4D4008
extern int gInventoryTabs[4][12];  // 0x4D4018

// Set once the screen has hidden itself for the placement mode. Name ours.
extern bool gHideCallbackDone; // 0x514C74

// Wii: NV5Tabs, each tab's title string and its two pictures. Field names ours.
struct NV5TabInfo {
    const char *mTitle;
    u32 mShader;
    u32 mSelectedShader;
};
extern const NV5TabInfo NV5Tabs[12]; // 0x4D3F78

inline NV5InteractorManager::~NV5InteractorManager()
{
    delete mBBH;
    mBBH = 0;
}

inline void NV5InteractorManager::EnterToolMode(NV5Target *target, int mode, UIInventoryItem *item)
{
    mTarget = target;
    mBBH->ShowBuildBuyHUD();
    mTarget->EnterToolMode();
    switch (mode) {
    case 0:
    default:
        mItem = item;
        EnterPlaceMode();
        break;
    case 1:
        if (GetObjectModule()->mModeBlockers.size() == 0) {
            mItem = 0;
            EnterGrabMode();
        } else {
            ExitInteractionMode();
        }
        break;
    }
}

inline void UIInventoryManager::RemoveItem(int tab, u32 index)
{
    mInventory->RemoveItem(GetItem(tab, index)->mIndex, 1);
    RebuildAll();
}

inline void NV5InteractorManager::Initialize()
{
    if (!mBBH)
        mBBH = new BBHTarget(true);
}

// Wii's UpdateBBHState, which the sell dialog's callback inlines on PS2.
inline void NV5InteractorManager::UpdateBBHStateInline(BBHPriceInfo *price, u32 shader, int mode,
                                                       bool sellingPig)
{
    mBBH->SetSellingPig(sellingPig);
    mBBH->SetBBHMode(mode);
    mBBH->SetCurrentPriceAndShaderID(price, shader);
}

inline void NV5InteractorManager::Update()
{
    if (mBBH && mBBH->IsBuildBuyHUDActive())
        mBBH->UpdateBuildBuyHUD();
}

void NV5Target::ExitBBHMode()
{
    mInventory.RebuildAllInline();
    mInteracting = false;
    mSelectedItem = 0;
    UpdatedSelectedItemInfo();
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "NV5Target::NV5VisibilityCallFunction Show");
    UIObjectBase::AptViewer_CallFunction("catShow", 0, 0, 0, 0);
    UISimulatorSupport::play_sound(0x76D81C2A);
}

inline void NV5InteractorManager::ExitInteractionModeInline()
{
    UISimulatorSupport::ClearActionMenu();
    UISimulatorSupport::set_interactor_to_null();
    mTarget->ExitBBHMode();
    mBBH->HideBuildBuyHUD();
    _gd.mBuildBuyMode = 0;
    mTarget->ExitToolMode();
}

void NV5InteractorManager::ExitInteractionMode()
{
    ExitInteractionModeInline();
}

void NV5InteractorManager::UpdateBBHState(BBHPriceInfo *price, u32 shader, int mode, bool sellingPig)
{
    UpdateBBHStateInline(price, shader, mode, sellingPig);
}

// Button 0 sells the object in hand and button 2 puts it back in the inventory.
void NV5InteractorManager::Sell_DialogSelectionCallback(int selection)
{
    mDialogOpen = false;
    switch (selection) {
    case 0:
        UISimulatorSupport::SellObjectInHand();
        break;
    case 1:
        return;
    case 2: {
        InteractorModule::GrabManipulator *manipulator =
            (InteractorModule::GrabManipulator *)InteractorModule::InteractorManager::GetSingleton()
                ->GetPlayerInteractor(0, 3);
        if (manipulator) {
            cXObject *object = manipulator->GetPlacementObject()->GetObjectInHand();
            if (mTarget && mTarget->AddObject(object))
                manipulator->DestroyObjectInHand((InteractorModule::GrabManipulator::eDestroyObjectContext)3);
            else
                mHelpDialog.SpawnHelpDialog("inv_full_dlg_title_shp", "inv_full_dlg_text_shp", 0, true, "ok");
        }
        break;
    }
    default:
        return;
    }
    UpdateBBHStateInline(0, 0, -1, false);
}

// Tool mode silences the catalog's browse sound; leaving it puts the sound back. The name list
// called 0x2E4D60 EnterToolMode too; the Wii's ExitToolMode is this body.
void NV5Target::EnterToolMode()
{
    mToolMode = 1;
    UnInstallAudio("CAT_SND_BROWSE");
}

void NV5Target::ExitToolMode()
{
    mToolMode = 0;
    InstallAudio("CAT_SND_BROWSE", 0x64AC15);
}

void NV5Target::Update()
{
    mInteractorManager.Update();
    mFireMarshall.LaunchWarnings();
}

void NV5Target::NV5VisibilityCallFunction(bool visible, bool interacting)
{
    mInteracting = interacting;
    if (visible) {
        mSelectedItem = 0;
        UpdatedSelectedItemInfo();
        CURTarget::Instance()->DelVisibilityRef(mCursorRef, "NV5Target::NV5VisibilityCallFunction Show");
        UIObjectBase::AptViewer_CallFunction("catShow", 0, 0, 0, 0);
    } else {
        mInteractorManager.Initialize();
        if (field_0x15c)
            UnInstall3DObject("CAT_ObjDisp3D");
        CURTarget::Instance()->AddVisibilityRef(mCursorRef, "NV5Target::NV5VisibilityCallFunction Show");
        UIObjectBase::AptViewer_CallFunction("catHide", 0, 0, 0, 0);
    }
}

void NV5Target::RemoveItem(UIInventoryItem *item)
{
    if (GetCurrentItem() == item) {
        mInventory.RemoveItem(mCurrentTab, mSelectedItem);
        mFireMarshall.UpdateFireCode();
    }
}

UIInventoryItem *NV5Target::GetCurrentItem()
{
    return mInventory.GetItem(mCurrentTab, mSelectedItem);
}

void NV5Target::SetCurrentTab(int tab)
{
    mCurrentTab = gInventoryTabs[m_Mode][tab];
}

bool NV5Target::IsItemChoosable(UIInventoryItem *item)
{
    if (item) {
        switch (m_Mode) {
        case 0:
        default:
            return item->GetItem()->GetSelector() != 0;
        case 1:
            return item->GetItem()->IsCarriable();
        case 2:
            return item->GetItem()->IsCultivatable();
        }
    }
    return false;
}

int NV5Target::GetNumTabs()
{
    return gInventoryTabCounts[m_Mode];
}

bool NV5Target::AddObject(cXObject *object)
{
    int added;
    if (object) {
        if (object->mSelector->GetDefinition()[0x44])
            added = mInventory.mInventory->AddOwnableItem(object);
        else
            added = mInventory.mInventory->AddObjectItem(object);
    } else {
        added = 0;
    }
    if (added) {
        mFireMarshall.UpdateFireCode();
        return true;
    }
    return false;
}

bool NV5Target::FlashScreenReady()
{
    UIScreenManager *manager = _globals.mScreenManager;
    if (manager->IsScreenManaged((UIScreenID)0x47))
        return false;
    return manager->IsScreenManaged((UIScreenID)0x2e) == 0;
}

// Both run the Sim's own tree 0x20A0, with the item's ID as the second parameter and 1 or 0 as
// the first: eat it, or take it in hand.
void NV5Target::DoEatFromInventory(UIInventoryItem *item)
{
    if (_globals.mPlayerPerson && item) {
        Behavior *behavior = _globals.mPlayerPerson->mSelector->mBehavior;
        s16 params[4] = { 1, item->GetInventoryItem()->GetID(), 0, 0 };
        _globals.mPlayerPerson->RunCheckTree(behavior, _globals.mPlayerPerson->mID, 0x20a0, params);
    }
}

void NV5Target::DoPutInHand(UIInventoryItem *item)
{
    if (_globals.mPlayerPerson && item) {
        Behavior *behavior = _globals.mPlayerPerson->mSelector->mBehavior;
        s16 params[4] = { 0, item->GetInventoryItem()->GetID() };
        _globals.mPlayerPerson->RunCheckTree(behavior, _globals.mPlayerPerson->mID, 0x20a0, params);
    }
}

bool NV5Target::DoWearFromInventory(UIInventoryItem *item)
{
    bool worn = true;
    if (_globals.mPlayerPerson && item && item->GetItem()) {
        ClothingItem *clothing = item->GetItem()->GetClothingItem();
        if (clothing) {
            InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (inventory &&
                !inventory->PutOnClothingItem(_globals.mPlayerPerson->mPersonData[12], clothing)) {
                UIAUDIO::Instance()->PlaySound(0x3804219F);
                worn = false;
            }
        }
    }
    return worn;
}

// An empty string strcpy copies through a call.
static const char sEmpty[] = "";

char *NV5Target::GetUnavailableList()
{
    if (m_Mode == 0 || m_Mode == 3)
        return 0;
    int count = mInventory.GetCount(mCurrentTab);
    if (count == 0)
        return 0;
    char *list = (char *)SimsAptMalloc(count * 4 + 1);
    strcpy(list, sEmpty);
    char *end = list;
    for (int i = 0; i < count; i++) {
        if (!IsItemChoosable(mInventory.GetItem(mCurrentTab, i))) {
            if (i < 10)
                Sprintf(end, "0%d,", i);
            else
                Sprintf(end, "%d,", i);
            end += strlen(end);
        }
    }
    return list;
}

// A token counts its units; anything else is one. Tab 3 sends -1 for one, which shows none.
char *NV5Target::GetCountList()
{
    int count = mInventory.GetCount(mCurrentTab);
    if (count == 0)
        return 0;
    char *list = (char *)SimsAptMalloc(count * 4 + count + 1);
    strcpy(list, sEmpty);
    char *end = list;
    for (int i = 0; i < count; i++) {
        int units = mInventory.GetItem(mCurrentTab, i)->GetCountInline();
        if (units < 1)
            units = 1;
        if (mCurrentTab == 3 && units < 2)
            units = -1;
        Sprintf(end, "%d,", units);
        end += strlen(end);
    }
    return list;
}

// The placed object takes its item's state and the item leaves the inventory; then grabbing
// goes on, unless something blocks build and buy mode.
int NV5InteractorManager::PlaceModeCallback(const InteractorModule::Interactor::CallbackData *data)
{
    InteractorModule::PlaceManipulator::CallbackData *place =
        (InteractorModule::PlaceManipulator::CallbackData *)data;
    switch (place->mState) {
    case 4:
        ExitInteractionModeInline();
        return 1;
    case 0:
        place->field_0xc = 0;
        UISimulatorSupport::GetInventoryFromCurrentFamily()->LoadItemInfo(
            mItem->mIndex, (cXObject *)place->field_0x14);
        mTarget->RemoveItem(mItem);
        if (GetObjectModule()->mModeBlockers.size() != 0)
            ExitInteractionModeInline();
        else
            EnterGrabMode();
        return 1;
    case 7:
        if (_gd.mHud)
            _gd.mHud->ToggleHutObjectTransparency();
        return 1;
    case 8:
        ExitInteractionModeInline();
        return 1;
    }
    return 0;
}

// Starts the grab tool where the place tool's cursor is, if it was the one in use.
void NV5InteractorManager::EnterGrabMode()
{
    UpdateBBHState(0, 0, 2, false);
    InteractorModule::GrabManipulator::GrabManipulatorParams params;
    params.mPlayer = 0;
    params.mUserData = (int)this;
    params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_GrabManipulatorCallback;
    params.field_0x18 = 1;
    InteractorModule::Interactor *interactor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 7);
    if (interactor) {
        params.mHasPos = 1;
        params.mPos = *interactor->GetPosOutOfLine();
    }
    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

void NV5InteractorManager::static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    NV5InteractorManager *manager = (NV5InteractorManager *)data->mUserData;
    if (manager)
        manager->PlaceModeCallback(data);
}

void NV5InteractorManager::static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    NV5InteractorManager *manager = (NV5InteractorManager *)data->mUserData;
    if (manager)
        manager->GrabModeCallback(data);
}

// Starts the place tool on the selected item, at a price of 0. A plaza shop object's is
// still multiplied by the sell back rate: the Wii starts from the item's price.
void NV5InteractorManager::EnterPlaceMode()
{
    BBHPriceInfo price;
    price.mPrice[1] = 1;
    price.mPrice[0] = 0;
    ObjSelector *selector = mItem->GetItem()->GetSelector();
    s16 *definition = selector->GetDefinition();
    if (definition && UISimulatorSupport::IsPlazaShopObject(definition[0x45], definition[0x28]))
        price.mPrice[0] = (int)(price.mPrice[0] * UISimulatorSupport::GetPlazaSellBackRate());
    price.mToolSet = true;
    UpdateBBHState(&price, mItem->GetItem()->GetSmallShader(), 0, false);
    InteractorModule::PlaceManipulator::PlaceManipulatorParams params;
    params.mPlayer = 0;
    params.mUserData = (int)this;
    params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_PlaceManipulatorCallback;
    params.mGUID = selector->GetGUID();
    params.field_0x18 = 1;
    params.field_0x20 = 0;
    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

// What the grab tool reports: 0 and 1 nothing in hand, 2 sell the object in hand, 3 one was
// picked up and its value and icon go on the build and buy display, 4 and 8 leave, 7 show or
// hide the huts.
int NV5InteractorManager::GrabModeCallback(const InteractorModule::Interactor::CallbackData *data)
{
    InteractorModule::PlaceManipulator::CallbackData *grab =
        (InteractorModule::PlaceManipulator::CallbackData *)data;
    switch (grab->mState) {
    case 4:
        ExitInteractionModeInline();
        return 1;
    case 1:
        UpdateBBHStateInline(0, 0, -1, false);
        return 1;
    case 0:
        UpdateBBHStateInline(0, 0, -1, false);
        return 1;
    case 3: {
        u32 shader = UISimulatorSupport::GetObjectIconFromObject((cXObject *)grab->field_0x10);
        BBHPriceInfo price;
        price.mPrice[1] = 1;
        price.mPrice[0] = UISimulatorSupport::GetObjectValue((cXObject *)grab->field_0x10);
        price.mToolSet = true;
        UpdateBBHStateInline(&price, shader, 2, false);
        return 1;
    }
    case 2:
        CreateSellDialog((cXObject *)grab->field_0x10);
        return 1;
    case 7:
        if (_gd.mHud)
            _gd.mHud->ToggleHutObjectTransparency();
        return 1;
    case 8:
        ExitInteractionModeInline();
        return 1;
    }
    return 0;
}

// Leaves the screen. In the browsing mode it returns to the pause menu's state unless b.
bool NV5Target::end_dialog(bool accepted, bool b)
{
    m_ReturnGUID = 0;
    m_ReturnInventoryIndex = 0;
    m_ReturnInventoryTokenId = 0;
    if (GetCurrentItem() && accepted && IsItemChoosable(GetCurrentItem())) {
        if (m_Mode == 2) {
            m_ReturnInventoryTokenId = GetCurrentItem()->GetInventoryItem()->GetToken()->mID;
        } else {
            m_ReturnGUID = GetCurrentItem()->GetItem()->GetSelector()->GetGUID();
            m_ReturnInventoryIndex = GetCurrentItem()->GetSimulatorIndex();
        }
    }
    switch (m_Mode) {
    case 0:
    default:
        if (b) {
            AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        } else {
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
        }
        break;
    case 3:
        AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        break;
    case 1:
    case 2:
        cXObject::overrideDialogReturnCode = 0;
        AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        break;
    }
    return true;
}

NV5InteractorManager::NV5InteractorManager() : mItem(0), mBBH(0)
{
}

NV5Target::NV5Target(NV5_InventoryMode mode)
    : mItemNames("CAT_item%s", 25, 2), mMotiveNames("CAT_MotiveIcon%s", 4, 1),
      mTabNames("CAT_TabIcon%s", 11, 1), mMovieExists(false), mFilter(0), field_0x14c(0),
      mSelectedItem(0), field_0x15c(false), mInteracting(true), mInventory(mode), mIsMale(false),
      field_0x438(false), mToolMode(false)
{
    if (_globals.mPlayerPerson) {
        mIsMale = _globals.mPlayerPerson->IsMale();
        field_0x438 = _globals.mPlayerPerson->GetPersonData(0x1D) != 0;
    }
    m_Mode = mode;
    mInventory.RebuildAllInline();
    UI_OBJECT_FUNCTORS(NV5Target);
    mBankName = "NV5Target";
    UIObjectBaseInit();
    H2DTarget::IncPause(true);
    if (_gd.mHud->mActionMenu)
        _gd.mHud->mActionMenu->CloseMenuInline(false);
    SetCurrentTab(m_restoreVisualTab[m_Mode]);
    InstallGetVariableCommand("CAT_exists");
    InstallGetVariableCommand("CAT_InitVisible");
    InstallGetVariableCommand("CAT_GetTabCount");
    InstallGetVariableCommand("CAT_ShowObjDisp2D");
    InstallGetVariableCommand("CAT_ShowObjDisp3D");
    InstallGetVariableCommand("CAT_SelectedTab");
    InstallGetVariableCommand("CAT_GetInitialTab");
    InstallGetVariableCommand("CAT_SelectedCell");
    InstallGetVariableCommand("CAT_MotiveBoxCount");
    InstallGetVariableCommand("CAT_UseSecondInfoLine");
    InstallGetVariableCommand("CAT_UseFirstInfoLine");
    InstallGetVariableCommand("CAT_UseMotiveText0");
    InstallGetVariableCommand("CAT_UseMotiveText1");
    InstallGetVariableCommand("CAT_UseMotiveText2");
    InstallGetVariableCommand("CAT_UseMotiveText3");
    InstallGetVariableCommand("CAT_UseGridBuyAni");
    InstallGetVariableCommand("CAT_ItemCount");
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand("CAT_ShowGrabCallout");
    InstallGetVariableCommand("CAT_FlowForward");
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");
    InstallGetVariableCommand("CAT_Count");
    InstallSetVariableCommand("CAT_TabsReady");
    InstallSetVariableCommand("CAT_CurrTab");
    InstallSetVariableCommand("CAT_Accept");
    InstallSetVariableCommand("CAT_Cancel");
    InstallSetVariableCommand("CAT_ShowCallback");
    InstallSetVariableCommand("CAT_HideCallback");
    InstallSetVariableCommand("CAT_ShowHelp");
    InstallSetVariableCommand("CAT_Pause");
    InstallSetVariableCommand("CAT_Grab");
    InstallSetVariableCommand("CAT_Hi");
    InstallSetVariableCommand("CAT_ScrollCB");
    InstallSetVariableCommand("CAT_ShadMax");
    InstallSetVariableCommand("CAT_ShadToItem");
    InstallGetLocalizableCommand("CAT_TabName");
    InstallGetLocalizableCommand("CAT_ScreenTitle");
    InstallGetLocalizableCommand("CAT_ObjName");
    InstallGetLocalizableCommand("CAT_ObjPrice");
    InstallGetLocalizableCommand("CAT_ObjDescription");
    InstallGetLocalizableCommand("CAT_ObjInfo1");
    InstallGetLocalizableCommand("CAT_ObjInfo2");
    InstallGetLocalizableCommand("CAT_MotiveValue0");
    InstallGetLocalizableCommand("CAT_MotiveValue1");
    InstallGetLocalizableCommand("CAT_MotiveValue2");
    InstallGetLocalizableCommand("CAT_MotiveValue3");
    InstallGetLocalizableCommand("CAT_XCallout");
    InstallAudio("CAT_SND_TAB_CHNG", 0x93914889);
    InstallAudio("CAT_SND_BROWSE", 0x64AC15);
    InstallAudio("CAT_SND_ERR", 0x6E2778B7);
    InstallAudio("CAT_SND_SEL", 0x374BDCEA);
    InstallAudio("CAT_SND_CANCEL", 0x2AAFF358);
    InstallAudio("CAT_SND_EXIT", 0xA9FA57FC);
    mFilter = pushAptButtonFilterALL("NV5Target");
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    UpdatedSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0xA6BE5F2D, 0);
    InstallCurrentTabShaders();
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x47);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "NV5Target::NV5Target");
    if (m_Mode >= 1 && m_Mode <= 3)
        AptViewer_CallFunction("showBlackPoly", 0, 0, 0, 0);
}

NV5Target::~NV5Target()
{
    mFireMarshall.EnforceFireCode();
    UIObjectBaseClean();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x47);
    popAptButtonFilter(mFilter);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "NV5Target::~NV5Target");
    InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy();
    if (m_Mode >= 1 && m_Mode <= 3)
        AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
    H2DTarget::ReleasePause(true);
}

// CAT_Accept uses the highlighted item: in the picking modes it is the answer, food is eaten,
// something for the hand is taken, clothes are put on, and anything else goes to be placed.
void NV5Target::SetVariable(const char *name, const char *value)
{
    if (varcmp("CAT_TabsReady", name)) {
    } else if (varcmp("CAT_CurrTab", name)) {
        int tab = 0;
        Sscanf(value, "%d", &tab);
        SetCurrentTab(tab);
        m_restoreVisualTab[m_Mode] = tab;
        UpdatedSelectedItemInfo();
        InstallCurrentTabShaders();
    } else if (varcmp("CAT_Accept", name)) {
        if (IsItemChoosable(GetCurrentItem())) {
            if (m_Mode == 1 || m_Mode == 2) {
                end_dialog(true, false);
            } else if (mFireMarshall.AllowPlacement()) {
                mPlacementMode = 0;
                NV5VisibilityCallFunction(false, true);
            } else {
                UIAUDIO::Instance()->PlaySound(0x3804219F);
            }
        } else {
            UIInventoryItem *item = GetCurrentItem();
            if (item && item->GetItem()->IsEatFromInventory() && mCurrentTab == 5) {
                if (!field_0x438)
                    DoEatFromInventory(item);
                end_dialog(true, true);
                mInventory.RebuildAllInline();
            } else if (m_Mode != 2 && item) {
                if (item->GetItem()->IsPutInHand()) {
                    if (!field_0x438)
                        DoPutInHand(item);
                    end_dialog(true, true);
                    mInventory.RebuildAllInline();
                } else if (item->GetItem()->IsEatFromInventory()) {
                    if (!field_0x438)
                        DoEatFromInventory(item);
                    end_dialog(true, true);
                    mInventory.RebuildAllInline();
                } else if (item->GetItem()->IsClothing()) {
                    bool failed = true;
                    ClothingItem *clothing = item->GetItem()->GetClothingItem();
                    if (clothing && clothing->isMale == mIsMale && DoWearFromInventory(item)) {
                        end_dialog(true, false);
                        mInventory.RebuildAllInline();
                        failed = false;
                    }
                    if (failed)
                        UIAUDIO::Instance()->PlaySound(0x3804219F);
                } else {
                    if (item->GetItem()->IsCultivatable())
                        UIAUDIO::Instance()->PlaySound(0x3804219F);
                    else
                        UIAUDIO::Instance()->PlaySound(0x3804219F);
                }
            } else {
                UIAUDIO::Instance()->PlaySound(0x3804219F);
            }
        }
    } else if (varcmp("CAT_Cancel", name)) {
        end_dialog(false, false);
    } else if (varcmp("CAT_Grab", name)) {
        if (GetObjectModule()->mModeBlockers.size() == 0) {
            mPlacementMode = 1;
            NV5VisibilityCallFunction(false, true);
        }
    } else if (varcmp("CAT_ShowCallback", name)) {
    } else if (varcmp("CAT_HideCallback", name)) {
        gHideCallbackDone = true;
        mInteractorManager.EnterToolMode(this, mPlacementMode, GetCurrentItem());
    } else if (varcmp("CAT_ShowHelp", name)) {
        mHelp.SpawnHelpDialog("fc_help_title", 0, false, 0);
    } else if (varcmp("CAT_Pause", name)) {
    } else if (varcmp("CAT_Hi", name)) {
        Sscanf(value, "%d", &mSelectedItem);
        UpdatedSelectedItemInfo();
    } else if (varcmp("CAT_ScrollCB", name)) {
    } else if (varcmp("CAT_ShadMax", name)) {
        int max = 0;
        Sscanf(value, "%d", &max);
    } else if (varcmp("CAT_ShadToItem", name)) {
        int slot;
        int index;
        Sscanf(value, "%d,%d", &slot, &index);
        if (index >= 0) {
            u32 shader = 0;
            UIInventoryItem *item = mInventory.GetItem(mCurrentTab, index);
            if (item)
                shader = item->GetItem()->GetSmallShader();
            if (shader)
                Install2DObject(mItemNames.GetString(slot), shader, 0);
            else
                Install2DObject(mItemNames.GetString(slot), get_blank_shader_id(), 0);
        } else {
            Install2DObject(mItemNames.GetString(slot), get_blank_shader_id(), 0);
        }
    }
}

// The values GetVariable copies; as arrays, not literals, strcpy stays a call.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";

int NV5Target::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x80);
    memset(result, 0, 0x80);
    if (varcmp("CAT_exists", name)) {
        UIAUDIO::Instance()->PlaySound(0x4C1C1203);
        mMovieExists = true;
        strcpy(result, sLoaded);
    } else if (varcmp("CAT_GetTabCount", name)) {
        int tabs = GetNumTabs();
        Sprintf(result, "%d", tabs);
    } else if (varcmp("CAT_InitVisible", name)) {
        strcpy(result, sOne);
    } else if (varcmp("CAT_ShowGrab", name)) {
        // Wii: ObjectModule::IsBuyAndBuildDisabled, inlined on PS2.
        if (GetObjectModule()->mModeBlockers.size())
            strcpy(result, sZero);
        else
            strcpy(result, sOne);
    } else if (varcmp("CAT_ShowObjDisp2D", name)) {
        strcpy(result, field_0x15c ? sZero : sOne);
    } else if (varcmp("CAT_ShowObjDisp3D", name)) {
        strcpy(result, field_0x15c ? sOne : sZero);
    } else if (varcmp("CAT_GetInitialTab", name)) {
        int tab = m_restoreVisualTab[m_Mode];
        Sprintf(result, "%d", tab);
        SetCurrentTab(tab);
    } else if (varcmp("CAT_SelectedTab", name)) {
        Sprintf(result, "%d", mCurrentTab);
    } else if (varcmp("CAT_SelectedCell", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_MotiveBoxCount", name)) {
        int count = 0;
        for (int i = 0; i < 3; i++) {
            if (mMotiveValues[i])
                count = i + 1;
        }
        Sprintf(result, "%d", count);
    } else if (varcmp("CAT_UseFirstInfoLine", name)) {
        bool use = false;
        if (GetCurrentItem() && GetCurrentItem()->GetNumInfoLines() > 0)
            use = true;
        strcpy(result, use ? sOne : sZero);
    } else if (varcmp("CAT_UseSecondInfoLine", name)) {
        bool use = false;
        if (GetCurrentItem() && GetCurrentItem()->GetNumInfoLines() > 1)
            use = true;
        strcpy(result, use ? sOne : sZero);
    } else if (strncmp("CAT_UseMotiveText", name, 0x11) == 0) {
        int i = 0;
        if (Sscanf(name, "CAT_UseMotiveText%d", &i) != 1)
            return 0;
        if (i < 0 || i >= 3)
            strcpy(result, sZero);
        else if (mMotiveValues[i] == 0)
            strcpy(result, sZero);
        else
            strcpy(result, UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[i]) ? sZero : sOne);
    } else if (varcmp("CAT_UseGridBuyAni", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_TotInv", name)) {
        Sprintf(result, "%d", mInventory.GetCount(mCurrentTab));
    } else if (varcmp("CAT_NewInv", name)) {
        strcpy(result, sOne);
    } else if (varcmp("CAT_Count", name)) {
        char *list = GetCountList();
        if (list) {
            SimsAptFreeFunc(result);
            result = list;
            strlen(result);
        }
    } else if (varcmp("CAT_FlowForward", name)) {
        strcpy(result, mInteracting ? sOne : sZero);
    } else if (varcmp("CAT_UnavInv", name)) {
        char *list = GetUnavailableList();
        if (list) {
            SimsAptFreeFunc(result);
            result = list;
            strlen(result);
        }
    } else if (varcmp(name, "CAT_ItemCount")) {
        // BUG: the count is read and -1 written, whatever it is.
        UIInventoryItem *item = GetCurrentItem();
        if (item)
            item->GetCountInline();
        Sprintf(result, "%d", -1);
    }
    strlen(result);
    return (int)result;
}

// CAT_XCallout is what the accept button would do with the highlighted item.
int NV5Target::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (varcmp("CAT_TabName", name)) {
        ewcscpy(text, _globals.GetPDAString(NV5Tabs[mCurrentTab].mTitle));
    } else if (varcmp("CAT_ScreenTitle", name)) {
        ewcscpy(text, _globals.GetPDAString("header_family_inventory"));
    } else if (varcmp("CAT_ObjName", name)) {
        UIInventoryItem *item = GetCurrentItem();
        if (!item)
            return 0;
        item->GetItem()->GetName(text);
    } else if (varcmp("CAT_ObjDescription", name)) {
        UIInventoryItem *item = GetCurrentItem();
        if (!item)
            return 0;
        item->GetItem()->GetDesc(text);
    } else if (varcmp("CAT_ObjInfo1", name)) {
        if (GetCurrentItem()) {
            UIInventoryItem *item = GetCurrentItem();
            if (!item->GetOwnerInfo(text))
                item->GetStatusInfo(text);
        }
    } else if (varcmp("CAT_ObjInfo2", name)) {
        if (GetCurrentItem())
            GetCurrentItem()->GetStatusInfo(text);
    } else if (strncmp("CAT_MotiveValue", name, 0xf) == 0) {
        int i = 0;
        if (Sscanf(name, "CAT_MotiveValue%d", &i) != 1)
            return 0;
        if (i < 0 || i >= 3 || mMotiveValues[i] == 0)
            return 0;
        if (UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[i]))
            return 0;
        makeNumberString(mMotiveValues[i], text);
    } else if (varcmp("CAT_XCallout", name)) {
        if (GetCurrentItem() && GetCurrentItem()->GetItem()) {
            if (GetCurrentItem()->GetItem()->IsPutInHand()) {
                if (!field_0x438)
                    ewcscpy(text, _globals.GetPDAString("callout_put_in_hand"));
            } else if (GetCurrentItem()->GetItem()->IsEatFromInventory()) {
                if (!field_0x438)
                    ewcscpy(text, _globals.GetPDAString("callout_eat"));
            } else if (IsItemChoosable(GetCurrentItem()) &&
                       GetCurrentItem()->GetItem()->IsCultivatable()) {
                ewcscpy(text, _globals.GetPDAString("callout_plant"));
            } else if (GetCurrentItem()->GetItem()->IsClothing() &&
                       GetCurrentItem()->GetItem()->GetClothingItem() &&
                       GetCurrentItem()->GetItem()->GetClothingItem()->isMale == mIsMale) {
                ewcscpy(text, _globals.GetPDAString("callout_wear"));
            } else if (GetCurrentItem()->GetItem()->GetSelector()) {
                ewcscpy(text, _globals.GetPDAString("callout_place"));
            }
        }
        if (m_Mode == 2 && ewcslen(text))
            ewcscpy(text, _globals.GetPDAString("callout_plant"));
    } else {
        return 0;
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}

// The highlighted item's picture or model and its motives.
void NV5Target::UpdatedSelectedItemInfo()
{
    UISimulatorSupport::UICatalogItemBase *item = 0;
    if (GetCurrentItem())
        item = GetCurrentItem()->GetItem();
    field_0x15c = false;
    u32 shader = 0;
    if (item) {
        u32 info[3];
        if (item->Get3DShader((ObjectDefinition *)info)) {
            field_0x15c = true;
            Install3DObject("CAT_ObjDisp3D", info[0], info[1], info[2], 0);
        } else if (!item->GetBigShader(&shader)) {
            shader = item->GetSmallShader();
        }
    }
    if (shader == 0)
        shader = get_blank_shader_id();
    Install2DObject("CAT_ObjDisp2D", shader, 0);
    memset(mMotiveValues, 0, sizeof(mMotiveValues));
    memset(mMotiveKinds, 0, sizeof(mMotiveKinds));
    if (item)
        item->GetMotives(mMotiveValues, mMotiveKinds);
    for (int i = 0; i < 3; i++) {
        shader = 0;
        if (mMotiveValues[i])
            shader = UISimulatorSupport::MotiveShaderIDs[mMotiveKinds[i]];
        else
            shader = get_blank_shader_id();
        if (shader == 0)
            shader = get_blank_shader_id();
        Install2DObject(mMotiveNames.GetString(i), shader, 0);
    }
}

void NV5Target::InstallCurrentTabShaders()
{
    for (int i = 0; i < 11; i++) {
        int tab = gInventoryTabs[m_Mode][i];
        if (tab >= 0) {
            if (mCurrentTab == tab)
                Install2DObject(mTabNames.GetString(i), NV5Tabs[tab].mSelectedShader, 0);
            else
                Install2DObject(mTabNames.GetString(i), NV5Tabs[tab].mShader, 0);
        } else {
            Install2DObject(mTabNames.GetString(i), get_blank_shader_id(), 0);
        }
    }
}

#ifdef NON_MATCHING
// Wii: GetTreeID, IsHutObject, IsDoor, IsGate and IsWindow. cXObject.cpp has the same bodies.
inline int cXObject::GetTreeID(ObjEntryPoint entry)
{
    return mSelector->GetFnTable()->HasFunction(entry);
}

static inline bool IsHutObject(cXObject *object) { return object->GetTypeOutOfLine() == 0x11; }

inline bool cXObject::IsDoor()
{
    bool door = false;
    if (GetTypeOutOfLine() == 8 && GetHeightOutOfLine() == 2 && (s16)GetTreeID(kObjEntryPortal) != 0)
        door = true;
    return door;
}

inline bool cXObject::IsGate()
{
    bool gate = false;
    if (GetTypeOutOfLine() == 8 && GetHeightOutOfLine() == 1 && (s16)GetTreeID(kObjEntryPortal) != 0)
        gate = true;
    return gate;
}

inline bool cXObject::IsWindow()
{
    bool window = false;
    if (GetTypeOutOfLine() == 8 && (s16)GetTreeID(kObjEntryPortal) == 0)
        window = true;
    return window;
}

// Every word matches. Parked because it holds the constant of a pointer to a member function, which
// the rebuild accepts only by an exception.
// Asks before the object in hand is sold. What is part of a building can't go in the inventory
// instead.
void NV5InteractorManager::CreateSellDialog(cXObject *object)
{
    if (object) {
        object->GetWasPlacedByPlayer();
        mDialog.field_0xc = 1;
        mDialog.field_0x14 = 0;
        mDialog.mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::ZeroInputCallback);
        mDialog.mClosedFunctor = makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::DialogClosedCallback);
        mDialog.field_0x14 = 0;
        mDialog.field_0x34 = _globals.GetNewUIString("yes", 0);
        mDialog.mNumButtons = 3;
        mDialog.field_0x4 = 2;
        mDialog.field_0x30 = _globals.GetPDAString("cat_sell_dialog_title");
        mDialog.field_0x2c = _globals.GetPDAString("cat_sell_dialog_body");
        mDialog.field_0x38 = _globals.GetNewUIString("no", 0);
        if (IsHutObject(object) || object->IsRoof() || object->IsStructure() || object->IsGate()
            || object->IsWindow() || object->IsDoor()) {
            mDialog.mNumButtons = 2;
            mDialog.field_0x4 = 1;
        } else {
            mDialog.field_0x3c = _globals.GetNewUIString("dlg_add_to_inventory", 0);
        }
        mDialog.mSelectionFunctor =
            makeFunctor((CBFunctor1<int> *)0, *this, &NV5InteractorManager::Sell_DialogSelectionCallback);
        UISimulatorSupport::play_sound(0xCD34ABDC);
        mDialogOpen = true;
        mDialog.SpawnDialog();
    }
}
#endif
