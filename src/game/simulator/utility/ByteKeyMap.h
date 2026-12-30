#ifndef GAME_SIMULATOR_UTILITY_BYTEKEYMAP_H
#define GAME_SIMULATOR_UTILITY_BYTEKEYMAP_H

#include "common/types.h"
#include "common/eastl.h"

// simstd::byte_key_map<N, T>: a map from the keys 0 to N - 1 to values of type T, kept as a
// bitset of the keys present and a vector of the values in key order. A key's value is at the
// index given by the number of keys set below it, counted a byte at a time through a table of
// bit counts, as SGI's bitset counts. The Wii build keeps every member out of line; PS2 inlines
// them all (EdithVariableSet's operator[] and Contains, 0x215868 and 0x2193B8).
namespace simstd {

// 0x49AE10: the number of bits set in each byte value.
extern unsigned char _S_bit_count[256];

template <int size>
struct _WordCount;

// Wii: _WordCount<4>::_M_count_bytes(const unsigned int &), the bits set in one word.
template <>
struct _WordCount<4> {
    static unsigned int _M_count_bytes(const unsigned int &word)
    {
        const unsigned char *p = (const unsigned char *)&word;
        return _S_bit_count[p[0]] + _S_bit_count[p[1]] + _S_bit_count[p[2]] + _S_bit_count[p[3]];
    }
};

template <unsigned int N, class T>
class byte_key_map {
public:
    typedef eastl::bitset<N> bitset_type;
    typedef eastl::vector<T, eastl::allocator> vector_type;

    // 0x10 bytes. Two iterators are equal when they have the same map and key; end() has key N.
    class _Byte_key_map_base_iterator {
    public:
        const bitset_type *mpKeys;   // 0x00
        const vector_type *mpValues; // 0x04
        unsigned int mKey;           // 0x08
        unsigned int mIndex;         // 0x0c  index into the values

        _Byte_key_map_base_iterator(const bitset_type *keys, const vector_type *values, unsigned int key,
                                    unsigned int index)
            : mpKeys(keys), mpValues(values), mKey(key), mIndex(index)
        {
        }
        bool operator!=(const _Byte_key_map_base_iterator &x) const
        {
            bool result = false;
            if (mpKeys != x.mpKeys || mKey != x.mKey)
                result = true;
            return result;
        }
    };

    class iterator : public _Byte_key_map_base_iterator {
    public:
        iterator() : _Byte_key_map_base_iterator(0, 0, N, 0) {}
        iterator(const bitset_type *keys, const vector_type *values, unsigned int key, unsigned int index)
            : _Byte_key_map_base_iterator(keys, values, key, index)
        {
        }
        // User-written, as on the Wii: an iterator passed by value then goes by address
        // (EdithVariableSet::ReconKeyBitSet).
        iterator(const iterator &x) : _Byte_key_map_base_iterator(x.mpKeys, x.mpValues, x.mKey, x.mIndex) {}
        T &value() const { return (*(vector_type *)this->mpValues)[this->mIndex]; }
        unsigned int key() const { return this->mKey; }
        // Wii: _M_increment, the next key set; past the last, end().
        iterator &operator++()
        {
            const unsigned int next = this->mpKeys->find_next(this->mKey);
            if (next != ~0U) {
                this->mKey = next;
                ++this->mIndex;
            } else {
                this->mIndex = this->mpValues->size();
                this->mKey = N;
            }
            return *this;
        }
    };

    class const_iterator : public _Byte_key_map_base_iterator {
    public:
        const_iterator(const bitset_type *keys, const vector_type *values, unsigned int key, unsigned int index)
            : _Byte_key_map_base_iterator(keys, values, key, index)
        {
        }
        const_iterator(const iterator &x)
            : _Byte_key_map_base_iterator(x.mpKeys, x.mpValues, x.mKey, x.mIndex)
        {
        }
        const T &value() const { return (*this->mpValues)[this->mIndex]; }
    };

    bitset_type mKeys;   // 0x00
    vector_type mValues; // after the bitset's words

    byte_key_map(const eastl::allocator &allocator) : mValues(allocator) {}
    byte_key_map(const byte_key_map &x) : mKeys(x.mKeys), mValues(x.mValues) {}

    unsigned int size() const { return mValues.size(); }
    iterator begin()
    {
        const unsigned int first = mKeys.find_first();
        return iterator(&mKeys, &mValues, first == ~0U ? N : first, 0);
    }
    iterator end() { return iterator(&mKeys, &mValues, N, size()); }
    const_iterator end() const { return const_iterator(&mKeys, &mValues, N, size()); }

    // The number of keys set up to and including key, or N + 1 when key isn't set.
    unsigned int _M_do_count_to(unsigned int key) const
    {
        unsigned int count = N + 1;
        if (key >= N)
            return N + 1;
        if (typename bitset_type::reference(mKeys, key)) {
            const int words = (key >> 5) + 1;
            const unsigned int bit = key & 31;
            const unsigned int mask = ~0U >> (32 - (bit + 1));
            const unsigned int lastByte = bit >> 3;
            count = 0;
            int i = 0;
            do {
                if (i + 1 == words) {
                    unsigned int word = *(mKeys.mWord + i) & mask;
                    const unsigned char *p = (const unsigned char *)&word;
                    const unsigned char *last = p + lastByte + 1;
                    for (; p < last; ++p)
                        count += _S_bit_count[*p];
                } else {
                    const unsigned int *p = &mKeys.mWord[i];
                    count += _WordCount<4>::_M_count_bytes(*p);
                }
            } while (++i < words);
        }
        return count;
    }
    unsigned int _M_do_find_key_index(unsigned int key) const
    {
        unsigned int index = _M_do_count_to(key);
        if (index != N + 1)
            index -= 1;
        return index;
    }
    iterator _M_find(const unsigned int &key) const
    {
        if (mValues.empty())
            return iterator(&mKeys, &mValues, N, size());
        const unsigned int index = _M_do_find_key_index(key);
        if (index != N + 1)
            return iterator(&mKeys, &mValues, key, index);
        return iterator(&mKeys, &mValues, N, size());
    }
    iterator find(const unsigned int &key) { return _M_find(key); }
    const_iterator find(const unsigned int &key) const { return _M_find(key); }
};

} // namespace simstd

#endif
