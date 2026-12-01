#ifndef GAME_SIMULATOR_OBJECTDATA_SMARTDATAFACTORY_H
#define GAME_SIMULATOR_OBJECTDATA_SMARTDATAFACTORY_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"

// Wii: SmartDataFactory, the one ISmartDataFactory (GetSmartDataFactory). It keeps an eastl::map
// from (kind, ObjectDataID) to a data provider at +4, not declared yet. Its vtable is 0x4BD6C0
// (the destructor stores it); its interface ID is 0x0BC37D68.
class SmartDataFactory : public ISmartDataFactory {
public:
    u8 mProviders[0x1c]; // 0x04  the map; the destructor frees its nodes through 0x25DC98
    s32 field_0x20;      // 0x20  the reference count

    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    // Wii: CreateObject(u32, u32, void **): the same as GetData with resource ID 0.
    int GetDataByResFile(u32 kind, u32 resFile, void *result);
    virtual void SetDataProvider(); // placeholder, Wii slot 5
    virtual ~SmartDataFactory();
};

#endif
