#include "game/simulator/objectdata/SmartDataFactory.h"

// Wii: gpSmartDataFactoryInstance.
extern SmartDataFactory *gpSmartDataFactoryInstance; // 0x4928C0

ISmartDataFactory *GetSmartDataFactory()
{
    if (!gpSmartDataFactoryInstance)
        gpSmartDataFactoryInstance = new SmartDataFactory;
    return gpSmartDataFactoryInstance;
}

// The map is built from a temporary allocator, as on Wii, which leaves 16 bytes at the
// bottom of the frame.
SmartDataFactory::SmartDataFactory()
    : mProviders(eastl::less<eastl::pair<u32, ObjectDataID> >(), eastl::allocator())
{
    field_0x20 = 0;
}
#include "game/simulator/objectdata/ObjectDataIDInline.h"

// The map's and its iterators' functions that the game has out of line, as in PlanManager.cpp.
typedef SmartDataFactory::ProviderMap ProviderMap;
typedef ProviderMap::iterator ProviderIterator;
typedef ProviderMap::const_iterator ProviderConstIterator;
template <> ProviderIterator::rbtree_iterator();
template <> ProviderIterator::rbtree_iterator(const ProviderIterator::node_type *node);
template <> ProviderMap::value_type *ProviderIterator::operator->() const;
template <> ProviderConstIterator::rbtree_iterator(const ProviderConstIterator::node_type *node);
template <> ProviderConstIterator::rbtree_iterator(const ProviderIterator &other);
template <> const ProviderMap::value_type *ProviderConstIterator::operator->() const;
template <> ProviderIterator ProviderMap::base_type::find(const eastl::pair<u32, ObjectDataID> &key);
template <> ProviderMap::base_type::insert_result ProviderMap::base_type::DoInsertValue(const ProviderMap::value_type &value, eastl::true_type);

static const u32 kResourceFile = 0x0BCF7843; // our name: the kind a whole file's provider is under

inline ISmartDataFactory::tDataProvider SmartDataFactory::GetDataProviderInline(u32 kind, const ObjectDataID &id) const
{
    eastl::pair<u32, ObjectDataID> key(kind, id);
    ProviderMap::const_iterator i = mProviders.find(key);
    if (i == mProviders.end()) {
        if (id.GetResourceID() != 0 || kind != kResourceFile)
            return GetDataProvider(kResourceFile, ObjectDataID(id.GetNamespaceID(), 0));
        return (tDataProvider)4;
    }
    return i->second;
}

int SmartDataFactory::GetData(u32 kind, const ObjectDataID &id, void *result)
{
    if (result == 0)
        return 0;
    int provider = GetDataProviderInline(kind, id);
    if (provider == 4) {
        switch (kind) {
        case 0x2BEB2426:
        case 0x9F2BC11C:
            provider = 3;
            break;
        default:
            provider = 0;
            break;
        }
    }
    return CreateFromProvider(kind, (tDataProvider)provider, result);
}

int SmartDataFactory::AddRef()
{
    return ++field_0x20;
}

int SmartDataFactory::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0xbc37d68:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int SmartDataFactory::Release()
{
    if (--field_0x20 != 0)
        return field_0x20;
    delete this;
    return 0;
}

int SmartDataFactory::GetDataByResFile(u32 kind, u32 resFile, void *result)
{
    return GetData(kind, ObjectDataID(resFile, 0), result);
}

SmartDataFactory::~SmartDataFactory()
{
}

ISmartDataFactory::tDataProvider SmartDataFactory::GetDataProvider(u32 kind, const ObjectDataID &id) const
{
    tDataProvider provider;
    eastl::pair<u32, ObjectDataID> key(kind, id);
    ProviderMap::const_iterator i = mProviders.find(key);
    if (i == mProviders.end()) {
        if (id.GetResourceID() != 0 || kind != kResourceFile)
            provider = GetDataProvider(kResourceFile, ObjectDataID(id.GetNamespaceID(), 0));
        else
            provider = (tDataProvider)4;
    } else {
        provider = i->second;
    }
    return provider;
}

void SmartDataFactory::SetDataProvider(u32 kind, const ObjectDataID &id, tDataProvider provider)
{
    eastl::pair<u32, ObjectDataID> key(kind, id);
    ProviderMap::iterator i;
    i = mProviders.find(key);
    if (i == mProviders.end())
        mProviders.insert(ProviderMap::value_type(key, provider));
    else
        i->second = provider;
}
