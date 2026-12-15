#include "game/ui/targets/tsc5/MSOTarget.h"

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
