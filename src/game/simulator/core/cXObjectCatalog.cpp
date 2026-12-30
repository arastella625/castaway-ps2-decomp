#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"

// Definition variable 0x44 picks the catalog entry; from 2000 to 2063 it is the object's own.
CatalogResource *cXObject::GetObjectCatalogResource()
{
    s16 id = GetData(0x44);
    ObjSelector *selector = mSelector->GetMasterSelector();
    if (id >= 2000 && id < 2064) {
        CatalogResourceImpl *resource = new CatalogResourceImpl();
        resource->Load(selector, id, selector->GetIsPerson());
        mCachedCatalogResource = resource;
    } else {
        mCachedCatalogResource = selector->GetSelectorCatalogResource();
    }
    return mCachedCatalogResource;
}
