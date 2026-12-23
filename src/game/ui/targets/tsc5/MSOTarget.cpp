#include "game/ui/targets/tsc5/MSOTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIAudio.h"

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
char *MSOTarget::GetNewlyAvailableList()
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
