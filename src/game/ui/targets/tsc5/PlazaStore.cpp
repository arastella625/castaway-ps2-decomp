#include "game/ui/targets/tsc5/PlazaStore.h"

ELocString PlazaStoreBakery::GetShopName()
{
    return _globals.GetNewUIString("store_bakery", 0);
}

void PlazaStoreBakery::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.mCategories = 1;
    filter.field_0x4 = 8;
    filter.mShopLevel = m_ShopLevel;
    mItemManager.Initialize(&filter);
}

ELocString PlazaStoreToystore::GetShopName()
{
    return _globals.GetNewUIString("store_toy", 0);
}

void PlazaStoreToystore::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.mCategories = 2;
    filter.field_0x4 = 8;
    filter.mShopLevel = m_ShopLevel;
    mItemManager.Initialize(&filter);
}

ELocString PlazaStoreEmporium::GetShopName()
{
    return _globals.GetNewUIString("store_emporium", 0);
}

void PlazaStoreEmporium::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.mCategories = 4;
    filter.field_0x4 = 8;
    filter.mShopLevel = m_ShopLevel;
    mItemManager.Initialize(&filter);
}

ELocString PlazaStoreSmoothie::GetShopName()
{
    return _globals.GetNewUIString("store_smoothie", 0);
}

void PlazaStoreSmoothie::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.mCategories = 8;
    filter.field_0x4 = 8;
    filter.mShopLevel = m_ShopLevel;
    mItemManager.Initialize(&filter);
}

ELocString PlazaStoreIceCream::GetShopName()
{
    return _globals.GetNewUIString("cart_ice_cream", 0);
}

void PlazaStoreIceCream::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.mCategories = 0x10;
    filter.field_0x4 = 8;
    filter.mShopLevel = m_ShopLevel;
    mItemManager.Initialize(&filter);
}

ELocString PlazaStoreCoffee::GetShopName()
{
    return _globals.GetNewUIString("cart_coffee", 0);
}

void PlazaStoreCoffee::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.mCategories = 0x20;
    filter.field_0x4 = 8;
    filter.mShopLevel = m_ShopLevel;
    mItemManager.Initialize(&filter);
}
