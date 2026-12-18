#include "game/ui/targets/tsc5/UICatalogItemObject.h"
#include "game/simulator/core/Inventory.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/tsc5/UISimulatorSupportInline.h"

// Empty: only the inlined base destructor's vtable store survives, then the delete.
UISimulatorSupport::UICatalogItemObject::~UICatalogItemObject()
{
}

ObjSelector *UISimulatorSupport::UICatalogItemObject::GetSelector()
{
    return mSelector;
}

bool UISimulatorSupport::UICatalogItemObject::IsEatFromInventory() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemObject::IsCultivatable() const
{
    return false;
}

bool UISimulatorSupport::UICatalogItemObject::IsClothing() const
{
    return false;
}

void UISimulatorSupport::UICatalogItemObject::AddToInventory(InventoryItems *a, int b) const
{
}

void UISimulatorSupport::UICatalogItemObject::GetName(u16 *name) const
{
    get_nameInline(mSelector, name);
}

void UISimulatorSupport::UICatalogItemObject::GetDesc(u16 *desc) const
{
    get_descInline(mSelector, desc);
}

// Not matched: 5 of 16 words. Wii's get_price, the definition's word 0x12 from the master
// selector. The game keeps the selector and its definition in v0 with `bnel` over a zeroing
// fall-through; this build puts the definition in v1 and branches to the zero. Tried: Wii's
// get_price and get_definition as inlines (6 words), nested ifs, a ternary for each step, the
// zero first, and `!= 0` tests in if/else (this one, 5).
#ifdef NON_MATCHING
int UISimulatorSupport::UICatalogItemObject::GetPrice() const
{
    if (mSelector == 0)
        return 0;
    ObjSelector *m = mSelector->GetMasterSelector();
    s16 *d;
    if (m != 0)
        d = m->GetDefinition();
    else
        d = 0;
    if (d != 0)
        return d[0x12];
    return 0;
}
#endif

// The definition's word 6.
int UISimulatorSupport::UICatalogItemObject::GetUnlockLevel() const
{
    if (mSelector) {
        s16 *definition = mSelector->GetDefinition();
        if (definition)
            return definition[6];
    }
    return 0;
}

int UISimulatorSupport::UICatalogItemObject::GetMotives(int *values, int *kinds) const
{
    return get_motives(mSelector, 3, values, kinds);
}

// The definition's word 0xC: whether the object goes into a Sim's hand.
bool UISimulatorSupport::UICatalogItemObject::IsPutInHand() const
{
    if (mSelector)
        return mSelector->GetDefinition()[0xc] != 0;
    return false;
}

bool UISimulatorSupport::UICatalogItemObject::CanAddToInventory(InventoryItems *inventory) const
{
    if (inventory)
        return inventory->CanHoldMoreNonTokens();
    return false;
}

// The definition's word 0x44 makes it an ownable item.
void UISimulatorSupport::UICatalogItemObject::AddToInventory(InventoryItems *inventory) const
{
    if (mSelector && inventory) {
        if (mSelector->GetDefinition()[0x44])
            inventory->AddOwnableItem(mSelector->GetGUID());
        else
            inventory->AddObjectItem(mSelector->GetGUID());
    }
}

int UISimulatorSupport::UICatalogItemObject::Get3DShader(ObjectDefinition *definition)
{
    return GetObjSelector3dDisplayInfo(mSelector, definition);
}

bool UISimulatorSupport::UICatalogItemObject::IsRecentlyUnlocked() const
{
    return false;
}

void UISimulatorSupport::UICatalogItemObject::SetRecentlyUnlockedStatus(bool a)
{
}

UISimulatorSupport::UICatalogItemObject::UICatalogItemObject()
{
    mSelector = 0;
}

// The icon is the type's own, or a stand-in when it has none.
// BUG: an object type with no resource data at all reads the icon through a null pointer.
void UISimulatorSupport::UICatalogItemObject::Initialize(int guid)
{
    mSelector = get_obj_selectorInline(guid);
    ObjectResData *data = GetResDataFromSelectorInline(mSelector);
    if (data->mIconShader)
        mSmallShader = data->mIconShader;
    else
        mSmallShader = 0xd59c7bb5;
}
