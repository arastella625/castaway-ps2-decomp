#include "game/ui/targets/tsc5/NV5Target.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/simulator/core/ObjectModule.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/interactor/GrabManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/BBHTarget.h"

// Each mode's tabs, in the order the screen shows them (-1 ends a short list), and their
// number. Names ours.
extern int gInventoryTabCounts[4]; // 0x4D4008
extern int gInventoryTabs[4][12];  // 0x4D4018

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
