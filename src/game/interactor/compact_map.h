#ifndef GAME_INTERACTOR_COMPACT_MAP_H
#define GAME_INTERACTOR_COMPACT_MAP_H

#include "common/eastl.h"

// Wii: simstd::compact_map, a map kept as a sorted vector of pairs. Only the interactor unit
// uses it on Wii (InteractorVisualizer's resource sets, InteractorResourceSet's models,
// shaders and textures, and InteractorInputManager's commands), so it lives here.
//
// Layout, from InteractorVisualizer::DestroyResourceSet's inlined pair copy: the vector at
// +0 (Wii's erase calls the vector's with the same this) and the compare object at +0x10,
// copied as one byte; 0x14 bytes in all.
namespace simstd {

template <class Key, class T, class Compare, class Allocator>
class compact_map : public eastl::vector<eastl::pair<Key, T>, Allocator> {
public:
    typedef eastl::vector<eastl::pair<Key, T>, Allocator> base_type;
    typedef eastl::pair<Key, T> value_type;
    typedef value_type *iterator;

    Compare mCompare; // 0x10

    compact_map() : base_type(static_cast<const Allocator &>(Allocator())), mCompare(Compare()) {}

    // The Wii's is a real function that tests for self-assignment before copying the vector
    // and the compare object (its __as__ at 0x80061900 for the shader map).
    compact_map &operator=(const compact_map &x)
    {
        if (this != &x) {
            base_type::operator=(x);
            mCompare = x.mCompare;
        }
        return *this;
    }

    // Wii: _M_find, a lower bound that returns end() when the key found is greater. The
    // branch order is the Wii's: the "not less" side first.
    iterator _M_find(const Key &key) const
    {
        const value_type *first = this->mpBegin;
        int len = this->mpEnd - first;
        while (len > 0) {
            int half = len >> 1;
            const value_type *middle = first;
            middle += half;
            if (!mCompare(middle->first, key)) {
                len = half;
            } else {
                first = middle + 1;
                len = len - half - 1;
            }
        }
        if (first != this->mpEnd && mCompare(key, first->first))
            first = this->mpEnd;
        return (iterator)first;
    }

    iterator find(const Key &key) { return _M_find(key); }

    // Wii: _M_lower_bound(value), the plain lower bound on the value's key; its branch order
    // is the "less" side first.
    iterator _M_lower_bound(const value_type &value)
    {
        value_type *first = this->mpBegin;
        int len = this->mpEnd - first;
        while (len > 0) {
            int half = len >> 1;
            value_type *middle = first;
            middle += half;
            if (mCompare(middle->first, value.first)) {
                first = middle + 1;
                len = len - half - 1;
            } else {
                len = half;
            }
        }
        return first;
    }

    // Wii: _M_insert(position, value): room for one more, then the vector's insert at the
    // same index.
    iterator _M_insert(iterator position, const value_type &value)
    {
        const int n = position - this->begin();
        this->reserve(this->size() + 1);
        // A named position, not the sum as the argument: that puts the begin first in the
        // add and the end in a0, as the game has (InteractorResourceSet::GetShader, 8 words).
        iterator it = this->begin() + n;
        return base_type::insert(it, value);
    }

    // Wii: insert, which is insert_unique: an existing key gets the new value and false.
    eastl::pair<iterator, bool> insert_unique(const value_type &value)
    {
        if (this->empty())
            return eastl::pair<iterator, bool>(_M_insert(this->begin(), value), true);
        iterator it = _M_lower_bound(value);
        if (it != this->end()) {
            if (it->first != value.first)
                return eastl::pair<iterator, bool>(_M_insert(it, value), true);
            it->second = value.second;
            return eastl::pair<iterator, bool>(it, false);
        }
        return eastl::pair<iterator, bool>(_M_insert(this->end(), value), true);
    }
    eastl::pair<iterator, bool> insert(const value_type &value) { return insert_unique(value); }

    // EASTL 1.03's vector::erase(position) for a class type: the rest move down one at a time,
    // then the last is destroyed.
    iterator erase(iterator position)
    {
        iterator const next = position + 1;
        if (next < this->mpEnd)
            eastl::copy(next, this->mpEnd, position);
        --this->mpEnd;
        this->mpEnd->~value_type();
        return position;
    }

    // Wii: erase(key), through _M_find.
    bool erase(const Key &key)
    {
        iterator it = _M_find(key);
        if (it != this->mpEnd) {
            erase(it);
            return true;
        }
        return false;
    }
};

}

#endif
