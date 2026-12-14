#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/ResFileData.h"

ELocString CatalogResourceImpl::GetName()
{
    return mName;
}

ELocString CatalogResourceImpl::GetDescription()
{
    return mDescription;
}

ELocString CatalogResourceImpl::GetShortName()
{
    return mShortName;
}

CatalogResourceImpl::~CatalogResourceImpl()
{
}

int CatalogResourceImpl::Load(ObjSelector *selector, s16 id, bool a)
{
    ResFileData *data = selector->mResFileData;
    const CatalogData *found = FindRes<const CatalogData>(data->mCatalog.begin(), data->mCatalog.end(), id);
    if (found) {
        mName = found->mName;
        mDescription = found->mDescription;
        mShortName = found->mShortName;
        return 0;
    }
    return -1;
}
