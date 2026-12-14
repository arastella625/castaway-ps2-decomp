#include "game/ui/targets/tsc5/PlazaStore.h"

// Each shop fills its list, shows the first entry and sets its own title icon.
PlazaStoreBakery::PlazaStoreBakery()
{
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0xF8DF1C30, 0);
}

PlazaStoreBakery::~PlazaStoreBakery()
{
}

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

PlazaStoreToystore::PlazaStoreToystore()
{
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0x8221CC76, 0);
}

PlazaStoreToystore::~PlazaStoreToystore()
{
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

PlazaStoreEmporium::PlazaStoreEmporium()
{
    field_0x160 = 3;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0xB7DD3E44, 0);
}

PlazaStoreEmporium::~PlazaStoreEmporium()
{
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

PlazaStoreSmoothie::PlazaStoreSmoothie()
{
    field_0x158 = false;
    field_0x15c = true;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0x338C5622, 0);
}

PlazaStoreSmoothie::~PlazaStoreSmoothie()
{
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

PlazaStoreIceCream::PlazaStoreIceCream()
{
    field_0x158 = false;
    field_0x15c = true;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0x04EC5813, 0);
}

PlazaStoreIceCream::~PlazaStoreIceCream()
{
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

PlazaStoreCoffee::PlazaStoreCoffee()
{
    field_0x158 = false;
    field_0x15c = true;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", 0x1FBFE098, 0);
}

PlazaStoreCoffee::~PlazaStoreCoffee()
{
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
