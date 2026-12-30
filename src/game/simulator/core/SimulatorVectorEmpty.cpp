#include "game/simulator/core/OwnableItem.h"
#include "game/simulator/utility/ByteKeyMap.h"

// Two more of the copies of vector::empty that the game calls.
template <>
bool eastl::vector<OwnableItem::OwnerInfo, eastl::allocator>::empty() const
{
    return mpBegin == mpEnd;
}

template <>
bool eastl::vector<simstd::byte_key_map<72, s16>, eastl::allocator>::empty() const
{
    return mpBegin == mpEnd;
}
