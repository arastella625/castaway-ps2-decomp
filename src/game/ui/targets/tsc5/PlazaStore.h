#ifndef GAME_UI_TARGETS_TSC5_PLAZASTORE_H
#define GAME_UI_TARGETS_TSC5_PLAZASTORE_H

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/ui/targets/tsc5/MSOTarget.h"

// Wii: the six plaza shops, each an MSOTarget with its own name string and catalog category.
// GetShopName and InitializeItemManager are virtuals on the Wii (MSOTarget's vtable has both);
// here they are plain members until MSOTarget's two bases are declared.
class PlazaStoreBakery : public MSOTarget {
public:
    ELocString GetShopName();
    void InitializeItemManager();
};

class PlazaStoreToystore : public MSOTarget {
public:
    ELocString GetShopName();
    void InitializeItemManager();
};

class PlazaStoreEmporium : public MSOTarget {
public:
    ELocString GetShopName();
    void InitializeItemManager();
};

class PlazaStoreSmoothie : public MSOTarget {
public:
    ELocString GetShopName();
    void InitializeItemManager();
};

class PlazaStoreIceCream : public MSOTarget {
public:
    ELocString GetShopName();
    void InitializeItemManager();
};

class PlazaStoreCoffee : public MSOTarget {
public:
    ELocString GetShopName();
    void InitializeItemManager();
};

#endif
