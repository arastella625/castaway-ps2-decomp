#include "game/simulator/core/Behavior.h"

template <class T>
inline ConsoleAutoRefCount<T>::ConsoleAutoRefCount(const ConsoleAutoRefCount<T> &other)
    : mObject(other.mObject)
{
    if (mObject)
        mObject->AddRef();
}

#include "game/simulator/objectdata/XObjLang.h"

typedef eastl::map<int, int, eastl::less<int>, eastl::allocator> IntMap;
typedef IntMap::iterator IntIterator;

// Out of line in the game (EASTLTreeIterator.cpp).
template <> IntIterator::rbtree_iterator(const IntIterator::node_type *node);
template <> IntIterator::rbtree_iterator(const IntIterator &other);
template <> IntMap::value_type &IntIterator::operator*() const;
template <> IntIterator IntMap::base_type::find(const int &key);
template <> IntIterator IntMap::base_type::lower_bound(const int &key);
template <> IntIterator IntMap::base_type::insert(IntIterator position, const IntMap::value_type &value);

static const u32 kStringSetType = 0x6bc37bc5;

// Wii's name. The resource with this ID from one of the caches, which loads it when it isn't there. A cache that
// already holds as many as it may (`most`) loads it into the object used least. 0 when it can't be loaded; for a
// string set that is remembered.
void *NamespaceSelector::GetCacheItem(s16 id, void *items, u32 type, int most)
{
    CacheList &cache = *(CacheList *)items;
    for (CacheList::iterator i = cache.begin(); i != cache.end(); i++) {
        if ((*i).mID == id) {
            (*i).mUses++;
            return (*i).mObject;
        }
    }
    if (type == kStringSetType && field_0x2c.find(id) != field_0x2c.end())
        return 0;
    if (cache.size() == (u32)most) {
        int fewest = 0x7fffffff;
        CacheList::iterator oldest = cache.end();
        for (CacheList::iterator i = cache.begin(); i != cache.end(); i++) {
            if ((*i).mUses < fewest) {
                fewest = (*i).mUses;
                oldest = i;
            }
        }
        if (oldest != cache.end()) {
            ObjectDataID dataID(mID, (u16)id);
            if (!(*oldest).mObject->LoadFromDataID(dataID)) {
                (*oldest).mID = 0;
                (*oldest).mUses = 0;
                if (type == kStringSetType) {
                    field_0x2c[id]++;
                    field_0x2c[id];
                }
                return 0;
            }
            (*oldest).mID = id;
            (*oldest).mUses = 1;
            return (*oldest).mObject;
        }
        return 0;
    }
    DataCache entry;
    ObjectDataID dataID(mID, (u16)id);
    GetSmartDataFactory()->GetData(type, dataID, entry.mObject.AsPPTypeParam());
    if (!entry.mObject->LoadFromDataID(dataID)) {
        entry.mObject = 0;
        if (type == kStringSetType) {
            field_0x2c[id]++;
            field_0x2c[id];
        }
        return 0;
    }
    entry.mID = id;
    entry.mUses = 1;
    cache.push_back(entry);
    return entry.mObject;
}
