#include "game/ui/targets/tsc5/UICatalogItemBase.h"

int UISimulatorSupport::UICatalogItemBase::Get3DShader(ObjectDefinition *a)
{
    return 0;
}

int UISimulatorSupport::UICatalogItemBase::GetBigShader(u32 *a)
{
    return 0;
}

ObjSelector *UISimulatorSupport::UICatalogItemBase::GetSelector()
{
    return 0;
}

const IngredientToken *UISimulatorSupport::UICatalogItemBase::GetIngredient()
{
    return 0;
}

// Wii: carriable is whether it goes into a Sim's hand.
bool UISimulatorSupport::UICatalogItemBase::IsCarriable()
{
    return IsPutInHand();
}

ClothingItem *UISimulatorSupport::UICatalogItemBase::GetClothingItem()
{
    return 0;
}
