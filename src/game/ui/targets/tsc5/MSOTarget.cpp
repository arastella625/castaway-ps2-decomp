#include "game/ui/targets/tsc5/MSOTarget.h"
#include "game/ui/targets/tsc5/UICatalogItemIngredient.h"
#include "game/ui/targets/tsc5/UICatalogItemObject.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// An empty string strcpy copies through a call.
static const char sEmpty[] = "";

// Leaves the shop. Something for the hand comes back out of the inventory it was just added
// to (the last item), and the tree that opened the shop places the object by its GUID; the
// food shops return the ingredient's ID.
bool MSOTarget::end_dialog(bool accepted)
{
    if (mClosing)
        return true;
    mClosing = true;
    m_ReturnGUID = 0;
    m_ReturnTokenID = 0;
    if (mBought) {
        if (mBought->IsCarriable()) {
            InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (inventory) {
                int last = inventory->mItems.size() - 1;
                inventory->RemoveItem(last, 1);
                m_ReturnGUID = mBought->GetSelector()->GetGUID();
            }
        } else if (mBought->GetIngredient() && field_0x15c) {
            m_ReturnTokenID = mBought->GetIngredient()->mID;
        }
    }
    // As KBXTarget::EndDialog's 64-bit code.
    long code = 0;
    if (accepted)
        code = 1;
    cXObject::overrideDialogReturnCode = code;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
    return true;
}

// BUG: the Wii asks item i; this asks the highlighted one each time, so the list is every
// number or none.
char *MSOTarget::GetUnavailableList()
{
    int count = mItemManager.GetNumItems();
    if (count == 0)
        return 0;
    char *list = (char *)SimsAptMalloc(count * 4);
    strcpy(list, sEmpty);
    char *end = list;
    for (int i = 0; i < count; i++) {
        if (mItemManager.GetItem(mCurrentItem)->GetUnlockLevel() > m_ShopLevel) {
            Sprintf(end, i < 10 ? "0%d," : "%d,", i);
            end += strlen(end);
        }
    }
    return list;
}

void MSOTarget::onHelpDialogSelection(int selection)
{
}

// The base class's own slot, emitted among the tsc5 targets. Empty on Wii too.
void HelpDialogCallback::onHelpDialogSelection(int selection)
{
}

void MSOTarget::Update()
{
}

// A shop with no name. The Wii returns its stack slot unset; PS2 returns a null string.
ELocString MSOTarget::GetShopName()
{
    ELocString name;
    name.entry = 0;
    return name;
}

void MSOTarget::InitializeItemManager()
{
}

bool MSOItemManager::TokenItemAllowable(const UISimulatorSupport::SelectorFilterFunctor *filter,
                                        const IngredientToken *token)
{
    // The two columns are words here: the shop's category at 0x34 and the level at 0x1c.
    const int *columns = (const int *)token;
    bool allowable = false;
    if (columns[0x34 / 4] == filter->mCategories)
        allowable = columns[0x1c / 4] <= filter->mShopLevel;
    return allowable;
}

UISimulatorSupport::UICatalogItemBase *MSOTarget::get_current_item()
{
    return mItemManager.GetItem(mCurrentItem);
}

// Buys the highlighted item into the family's inventory. The amount spent is added to
// m_ReturnPoints; a full inventory shows a message instead.
bool MSOTarget::PurchaseSelectedItem()
{
    if (get_current_item() == 0)
        return false;
    mBought = get_current_item();
    int points = GetSimPetPoints();
    InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    if (inventory == 0)
        return false;
    int price = mBought->GetPrice();
    if (points < price) {
        mBought = 0;
        return false;
    }
    if (!mBought->CanAddToInventory(inventory)) {
        mBought = 0;
        mHelp.mConfig = true;
        mHelp.SpawnHelpDialog("inv_full_dlg_title_shp", "inv_full_dlg_text_shp", 0, true, "ok");
        return false;
    }
    if (mBought->GetIngredient()) {
        if (field_0x158)
            mBought->AddToInventory(inventory, field_0x160);
    } else {
        mBought->AddToInventory(inventory);
    }
    m_ReturnPoints += price;
    UISimulatorSupport::RecordPetPointsSpent(price);
    mPurchased = true;
    UIAUDIO::Instance()->PlaySound(0x374BDCEA);
    if (!field_0x158)
        end_dialog(false);
    return true;
}

char *MSOTarget::GetNewlyAvailableList()
{
    int count = mItemManager.GetNumItems();
    if (count == 0)
        return 0;
    char *list = (char *)SimsAptMalloc(count * 4);
    strcpy(list, sEmpty);
    char *end = list;
    for (int i = 0; i < count; i++) {
        if (mItemManager.GetItem(i)->IsRecentlyUnlocked()) {
            Sprintf(end, i < 10 ? "0%d," : "%d,", i);
            end += strlen(end);
        }
    }
    return list;
}

MSOTarget::~MSOTarget()
{
    UIObjectBaseClean();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x47);
    popAptButtonFilter(mFilter);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "MSOTarget::~MSOTarget");
}

// CAT_ShadToItem is "slot,item": which item a slot of the grid shows, or -1 for none.
void MSOTarget::SetVariable(const char *name, const char *value)
{
    char text[64];
    text[0] = 0;
    if (varcmp("CAT_TabsReady", name)) {
    } else if (varcmp("CAT_CurrTab", name)) {
    } else if (varcmp("CAT_Accept", name)) {
        if (!PurchaseSelectedItem()) {
            play_error_sound();
            mPurchased = false;
        }
    } else if (varcmp("CAT_Cancel", name)) {
        end_dialog(false);
    } else if (varcmp("CAT_ShowCallback", name)) {
    } else if (varcmp("CAT_HideCallback", name)) {
    } else if (varcmp("CAT_ShowHelp", name)) {
        mHelp.SpawnHelpDialog("fc_help_title", 0, false, 0);
    } else if (varcmp("CAT_Pause", name)) {
    } else if (varcmp("CAT_Hi", name)) {
        Sscanf(value, "%d", &mCurrentItem);
        UpdateSelectedItemInfo();
    } else if (varcmp("CAT_ScrollCB", name)) {
    } else if (varcmp("CAT_ShadMax", name)) {
        int max = 0;
        Sscanf(value, "%d", &max);
    } else if (varcmp("CAT_ShadToItem", name)) {
        int slot;
        int item;
        Sscanf(value, "%d,%d", &slot, &item);
        if (item >= 0) {
            u32 shader = mItemManager.GetItem(item)->GetSmallShader();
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
static const char sMinusOne[] = "-1";

int MSOTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x80);
    memset(result, 0, 0x80);
    if (varcmp("CAT_exists", name)) {
        field_0x148 = true;
        strcpy(result, sLoaded);
    } else if (varcmp("CAT_GetTabCount", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_GetInitialTab", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_InitVisible", name)) {
        strcpy(result, sOne);
    } else if (varcmp("CAT_ShowObjDisp2D", name)) {
        strcpy(result, mShow3D ? sZero : sOne);
    } else if (varcmp("CAT_ShowObjDisp3D", name)) {
        strcpy(result, mShow3D ? sOne : sZero);
    } else if (varcmp("CAT_SelectedTab", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_SelectedCell", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_MotiveBoxCount", name)) {
        int count = 0;
        for (int i = 0; i < 4; i++) {
            if (mMotiveValues[i])
                count = i + 1;
        }
        Sprintf(result, "%d", count);
    } else if (varcmp("CAT_UseFirstInfoLine", name)) {
        strcpy(result, sOne);
    } else if (varcmp("CAT_UseSecondInfoLine", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_HiliteMoney", name)) {
        strcpy(result, sZero);
    } else if (varcmp("CAT_HilitePoints", name)) {
        strcpy(result, sOne);
    } else if (strncmp("CAT_UseMotiveText", name, 0x11) == 0) {
        int i = 0;
        if (Sscanf(name, "CAT_UseMotiveText%d", &i) != 1)
            return 0;
        if (i < 0 || i >= 4)
            strcpy(result, sZero);
        else if (mMotiveValues[i] == 0)
            strcpy(result, sZero);
        else
            strcpy(result, UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[i]) ? sZero : sOne);
    } else if (varcmp("CAT_UseGridBuyAni", name)) {
        strcpy(result, mPurchased ? sOne : sZero);
    } else if (varcmp("CAT_TotInv", name)) {
        Sprintf(result, "%d", mItemManager.GetNumItems());
    } else if (varcmp("CAT_NewInv", name)) {
        char *list = GetNewlyAvailableList();
        if (list) {
            SimsAptFreeFunc(result);
            result = list;
        }
    } else if (varcmp("CAT_UnavInv", name)) {
        char *list = GetUnavailableList();
        if (list) {
            SimsAptFreeFunc(result);
            result = list;
        }
    } else if (varcmp("CAT_ShowGrab", name)) {
        // Wii: ObjectModule::IsBuyAndBuildDisabled, inlined on PS2.
        if (GetObjectModule()->mModeBlockers.size())
            strcpy(result, sZero);
        else
            strcpy(result, sOne);
    } else if (varcmp("CAT_ItemCount", name)) {
        strcpy(result, sMinusOne);
    }
    strlen(result);
    return (int)result;
}

int MSOTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (varcmp("CAT_TabName", name)) {
    } else if (varcmp("CAT_ScreenTitle", name)) {
        ewcscpy(text, GetShopName());
    } else if (varcmp("CAT_ObjName", name)) {
        UISimulatorSupport::UICatalogItemBase *item = get_current_item();
        if (!item)
            return 0;
        item->GetName(text);
    } else if (varcmp("CAT_ObjDescription", name)) {
        UISimulatorSupport::UICatalogItemBase *item = get_current_item();
        if (!item)
            return 0;
        item->GetDesc(text);
    } else if (varcmp("CAT_ObjInfo1", name)) {
        UISimulatorSupport::UICatalogItemBase *item = get_current_item();
        if (!item)
            return 0;
        UISimulatorSupport::MakeCatalogPricePetpointString(text, item->GetPrice(),
                                                          item->GetPrice() > GetSimPetPoints());
    } else if (varcmp("CAT_ObjInfo2", name)) {
        return 0;
    } else if (strncmp("CAT_MotiveValue", name, 0xf) == 0) {
        int i = 0;
        if (Sscanf(name, "CAT_MotiveValue%d", &i) != 1)
            return 0;
        if (i < 0 || i >= 4)
            return 0;
        if (mMotiveValues[i] == 0)
            return 0;
        if (UISimulatorSupport::IsSkillCatalogRating(mMotiveKinds[i]))
            return 0;
        makeNumberString(mMotiveValues[i], text);
    } else if (varcmp("CAT_Money", name)) {
        makeMoneyString(GetSimulatorFunds(), text, true);
    } else if (varcmp("CAT_Points", name)) {
        makePetPointString(GetSimPetPoints(), text, true);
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
void MSOTarget::UpdateSelectedItemInfo()
{
    UISimulatorSupport::UICatalogItemBase *item = mItemManager.GetItem(mCurrentItem);
    mShow3D = false;
    u32 shader;
    if (item) {
        u32 info[3];
        if (item->Get3DShader((ObjectDefinition *)info)) {
            mShow3D = true;
            Install3DObject("CAT_ObjDisp3D", info[0], info[1], info[2], 0);
        } else if (item->GetBigShader(&shader)) {
            Install2DObject("CAT_ObjDisp2D", shader, 0);
        } else {
            Install2DObject("CAT_ObjDisp2D", item->GetSmallShader(), 0);
        }
    } else {
        mShow3D = false;
        Install2DObject("CAT_ObjDisp2D", get_blank_shader_id(), 0);
    }
    memset(mMotiveValues, 0, sizeof(mMotiveValues));
    memset(mMotiveKinds, 0, sizeof(mMotiveKinds));
    if (item) {
        item->GetMotives(mMotiveValues, mMotiveKinds);
        for (int i = 0; i < 4; i++) {
            shader = get_blank_shader_id();
            if (mMotiveValues[i])
                shader = UISimulatorSupport::MotiveShaderIDs[mMotiveKinds[i]];
            Install2DObject(mMotiveNames.GetString(i), shader, 0);
        }
        item->SetRecentlyUnlockedStatus(false);
    }
}

MSOTarget::MSOTarget()
    : mItemNames("CAT_item%s", 0x19, 2), mMotiveNames("CAT_MotiveIcon%s", 4, 1), mFilter(0), field_0x140(0),
      mCurrentItem(0), field_0x148(false), mPurchased(false), mShow3D(false), mClosing(false),
      field_0x158(true), field_0x15c(false), field_0x160(1), mBought(0), field_0x190(0)
{
    m_ReturnGUID = 0;
    m_ReturnTokenID = 0;
    m_ReturnPoints = 0;
    UI_OBJECT_FUNCTORS(MSOTarget);
    mBankName = "MSOTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("CAT_exists");
    InstallGetVariableCommand("CAT_InitVisible");
    InstallGetVariableCommand("CAT_GetTabCount");
    InstallGetVariableCommand("CAT_ShowObjDisp2D");
    InstallGetVariableCommand("CAT_ShowObjDisp3D");
    InstallGetVariableCommand("CAT_SelectedTab");
    InstallGetVariableCommand("CAT_GetInitialTab");
    InstallGetVariableCommand("CAT_SelectedCell");
    InstallGetVariableCommand("CAT_MotiveBoxCount");
    InstallGetVariableCommand("CAT_UseFirstInfoLine");
    InstallGetVariableCommand("CAT_UseSecondInfoLine");
    InstallGetVariableCommand("CAT_HiliteMoney");
    InstallGetVariableCommand("CAT_HilitePoints");
    InstallGetVariableCommand("CAT_UseMotiveText0");
    InstallGetVariableCommand("CAT_UseMotiveText1");
    InstallGetVariableCommand("CAT_UseMotiveText2");
    InstallGetVariableCommand("CAT_UseMotiveText3");
    InstallGetVariableCommand("CAT_UseGridBuyAni");
    InstallGetVariableCommand("CAT_ItemCount");
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");
    InstallSetVariableCommand("CAT_TabsReady");
    InstallSetVariableCommand("CAT_CurrTab");
    InstallSetVariableCommand("CAT_Accept");
    InstallSetVariableCommand("CAT_Cancel");
    InstallSetVariableCommand("CAT_ShowCallback");
    InstallSetVariableCommand("CAT_HideCallback");
    InstallSetVariableCommand("CAT_ShowHelp");
    InstallSetVariableCommand("CAT_Pause");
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
    InstallGetLocalizableCommand("CAT_Money");
    InstallGetLocalizableCommand("CAT_Points");
    Install2DObject("CAT_ObjDisp2D", 0xD2205195, 0);
    InstallAudio("CAT_SND_TAB_CHNG", 0x93914889);
    InstallAudio("CAT_SND_BROWSE", 0x64AC15);
    InstallAudio("CAT_SND_ERR", 0x6E2778B7);
    InstallAudio("CAT_SND_SEL", 0x374BDCEA);
    InstallAudio("CAT_SND_CANCEL", 0x2AAFF358);
    mFilter = pushAptButtonFilterALL("MSOTarget");
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x47);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "MSOTarget::MSOTarget");
}

int sort_shopitem_by_cost(const void *a, const void *b)
{
    if (a == b)
        return 0;
    int first = ((const MSOItemPtr *)a)->mItem->GetPrice();
    int second = ((const MSOItemPtr *)b)->mItem->GetPrice();
    if (first == second)
        return 0;
    return first < second ? -1 : 1;
}

// The shop's list: the objects and then the ingredients that the filter allows, by price.
void MSOItemManager::Initialize(UISimulatorSupport::SelectorFilterFunctor *filter)
{
    ObjSelector **all = 0;
    u32 allCount = 0;
    ObjSelector **allowed;
    u32 allowedCount;
    UISimulatorSupport::CreateObjectFolderSelectorArray(&all, &allCount);
    UISimulatorSupport::CreateFilteredObjectFolderSelectorArray(&allowed, &allowedCount, all, allCount,
                                                                filter);
    int tokens = 0;
    const IngredientToken *rows[376];
    IngredientManager *manager = GetIngredientManager();
    int rowCount = manager->mIngredientCount;
    manager->GetIngredientTokens(rows, rowCount);
    for (int i = 0; i < rowCount; i++) {
        if (rows[i] && TokenItemAllowable(filter, rows[i]))
            tokens++;
    }
    delete[] mItems;
    mCount = allowedCount + tokens;
    if (mCount == 0) {
        delete[] allowed;
        delete[] all;
        mItems = 0;
        return;
    }
    mItems = new MSOItemPtr[mCount];
    if (allowed) {
        for (u32 j = 0; j < allowedCount; j++) {
            UISimulatorSupport::UICatalogItemObject *item = new UISimulatorSupport::UICatalogItemObject;
            item->Initialize(allowed[j]->GetGUID());
            mItems[j].mItem = item;
        }
    }
    int n = 0;
    for (int i = 0; i < rowCount && rows[i]; i++) {
        if (TokenItemAllowable(filter, rows[i])) {
            UISimulatorSupport::UICatalogItemIngredient *item =
                new UISimulatorSupport::UICatalogItemIngredient;
            item->Initialize(rows[i]);
            mItems[n + allowedCount].mItem = item;
            n++;
        }
    }
    qsort(mItems, mCount, sizeof(MSOItemPtr), sort_shopitem_by_cost);
    delete[] allowed;
    delete[] all;
}
