#ifndef GAME_SIMULATOR_OBJECTDATA_SMARTDATAFACTORY_H
#define GAME_SIMULATOR_OBJECTDATA_SMARTDATAFACTORY_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/Behavior.h"

// Wii: SmartDataFactory, the one ISmartDataFactory (GetSmartDataFactory). It keeps an eastl::map
// from (kind, ObjectDataID) to a data provider at +4. Its vtable is 0x4BD6C0
// (the destructor stores it); its interface ID is 0x0BC37D68.
class SmartDataFactory : public ISmartDataFactory {
public:
    // The destructor frees the map's nodes through 0x25DC98.
    typedef eastl::map<eastl::pair<u32, ObjectDataID>, ISmartDataFactory::tDataProvider,
                       eastl::less<eastl::pair<u32, ObjectDataID> >, eastl::allocator> ProviderMap;
    ProviderMap mProviders; // 0x04
    s32 field_0x20;      // 0x20  the reference count

    SmartDataFactory(); // 0x25CBB0

    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    // Wii: CreateObject(u32, u32, void **): the same as GetData with resource ID 0.
    int GetDataByResFile(u32 kind, u32 resFile, void *result);
    // Wii: CreateObject. Finds which source the kind comes from, and makes the object.
    int GetData(u32 kind, const ObjectDataID &id, void *result); // 0x259458
    virtual void SetDataProvider(u32 kind, const ObjectDataID &id, tDataProvider provider); // Wii slot 5
    // Wii: GetDataProvider, inlined in GetData: the provider set for this kind and ID, else the
    // one for the whole resource file, else 4.
    tDataProvider GetDataProvider(u32 kind, const ObjectDataID &id) const; // 0x25CD48
    inline tDataProvider GetDataProviderInline(u32 kind, const ObjectDataID &id) const;
    // Our name: makes an object of the kind's class for that provider.
    int CreateFromProvider(u32 kind, tDataProvider provider, void *result); // 0x259598
    virtual ~SmartDataFactory();
};
STATIC_ASSERT(SmartDataFactory_size, sizeof(SmartDataFactory) == 0x24);

#endif
