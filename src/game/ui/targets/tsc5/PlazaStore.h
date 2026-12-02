#ifndef GAME_UI_TARGETS_TSC5_PLAZASTORE_H
#define GAME_UI_TARGETS_TSC5_PLAZASTORE_H

#pragma interface

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/ui/targets/tsc5/MSOTarget.h"

// Wii: the six plaza shops, each an MSOTarget with its own name string and catalog category.
// Each overrides only the destructor, GetShopName and InitializeItemManager; all six share
// MSOTarget's HelpDialogCallback vtable (0x4D3840).

// PS2 vtable 0x4D37F0.
class PlazaStoreBakery : public MSOTarget {
public:
    PlazaStoreBakery(); // 0x2E2F70
    virtual ~PlazaStoreBakery();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
};

// PS2 vtable 0x4D37A0.
class PlazaStoreToystore : public MSOTarget {
public:
    PlazaStoreToystore(); // 0x2E30A0
    virtual ~PlazaStoreToystore();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
};

// PS2 vtable 0x4D3750.
class PlazaStoreEmporium : public MSOTarget {
public:
    PlazaStoreEmporium(); // 0x2E31D0
    virtual ~PlazaStoreEmporium();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
};

// PS2 vtable 0x4D3700.
class PlazaStoreSmoothie : public MSOTarget {
public:
    PlazaStoreSmoothie(); // 0x2E3308
    virtual ~PlazaStoreSmoothie();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
};

// PS2 vtable 0x4D36B0.
class PlazaStoreIceCream : public MSOTarget {
public:
    PlazaStoreIceCream(); // 0x2E3440
    virtual ~PlazaStoreIceCream();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
};

// PS2 vtable 0x4D3660.
class PlazaStoreCoffee : public MSOTarget {
public:
    PlazaStoreCoffee(); // 0x2E3578
    virtual ~PlazaStoreCoffee();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
};

#endif
