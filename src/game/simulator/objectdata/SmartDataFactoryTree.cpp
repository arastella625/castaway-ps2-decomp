#include "game/simulator/objectdata/SmartDataFactory.h"
#include "game/simulator/objectdata/ObjectDataIDInline.h"

// The provider map's tree functions that the game has out of line.
inline bool operator<(const ObjectDataID &a, const ObjectDataID &b)
{
    return a.field_0x0 < b.field_0x0 || (a.field_0x0 == b.field_0x0 && a.field_0x4 < b.field_0x4);
}

// EASTL's.
inline bool operator<(const eastl::pair<u32, ObjectDataID> &a, const eastl::pair<u32, ObjectDataID> &b)
{
    return a.first < b.first || (!(b.first < a.first) && a.second < b.second);
}

typedef SmartDataFactory::ProviderMap::base_type ProviderTree;

// Inlined here, unlike 0x25DD00, the copy the factory itself calls.
template <>
inline ProviderTree::iterator::rbtree_iterator(const ProviderTree::node_type *node)
    : mpNode((ProviderTree::node_type *)node)
{
}

template <>
ProviderTree::iterator ProviderTree::find(const eastl::pair<u32, ObjectDataID> &key)
{
    return find_impl(key);
}

template <>
void ProviderTree::DoNukeSubtree(ProviderTree::node_type *node)
{
    nuke_impl(node);
}

template <>
ProviderTree::iterator ProviderTree::DoInsertValueImpl(ProviderTree::node_type *parent,
                                                       const ProviderTree::value_type &value, bool forceToLeft)
{
    return insert_impl(parent, value, forceToLeft);
}

template <>
ProviderTree::insert_result ProviderTree::DoInsertValue(const ProviderTree::value_type &value, eastl::true_type)
{
    return insert_unique(value);
}

template <>
ProviderTree::value_type *ProviderTree::iterator::operator->() const
{
    return &mpNode->mValue;
}
