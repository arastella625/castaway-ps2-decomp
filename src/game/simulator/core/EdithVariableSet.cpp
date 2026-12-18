#include "game/simulator/core/EdithVariableSet.h"
#include "common/ReconBuffer.h"

// 0x2541C0. The temporary allocator is the 16-byte frame with nothing saved in it.
EdithVariableSet::EdithVariableSet() : mMap(eastl::allocator())
{
    mCached[0] = 0;
    mCached[1] = 0;
    mCached[2] = 0;
    mCached[4] = 0;
    mCached[5] = 0;
    mCached[3] = 0;
    mCached[6] = 0;
    mCached[7] = 0;
}

// 0x254228
EdithVariableSet::~EdithVariableSet()
{
}

// 0x214EB0
EdithVariableSet::EdithVariableSet(const EdithVariableSet &other) : mMap(other.mMap), mType(other.mType)
{
    for (int i = 0; i < 8; i++)
        mCached[i] = other.mCached[i];
}

// 0x215868. Eight variables come from the copy kept in the object; the rest from the object's
// own map, then from its type's map.
const s16 &EdithVariableSet::operator[](int index) const
{
    if (!s_serializing) {
        const int slot = s_indexLookup[index];
        if (slot >= 0)
            return mCached[slot];
    }
    VariableMap::const_iterator it = mMap.find(index);
    if (it != mMap.end())
        return it.value();
    VariableMap *category = GetCategoryVariableMap(mType);
    it = category->find(index);
    if (it != category->end())
        return it.value();
    return s_InvalidReference;
}

// 0x2193B8
int EdithVariableSet::Contains(int index)
{
    VariableMap::iterator it = mMap.find(index);
    if (it != mMap.end())
        return 1;
    VariableMap *category = GetCategoryVariableMap(mType);
    it = category->find(index);
    return it != category->end();
}

// 0x2190E0. Every variable the object has of its own goes back to 0.
void EdithVariableSet::Reset()
{
    for (VariableMap::iterator it = mMap.begin(); it != mMap.end(); ++it)
        it.value() = 0;
}

#ifdef NON_MATCHING
// 0x218F68, 91 of 96 words line up (the game has 94). The game loads the 3 both loops compare
// with into a saved register once, before the mode test; this loads it before each loop. Tried:
// for and do-while loops, the word pointer set at the top or the bottom, the counter set in each
// loop, reset() written out.
// 0x218F68. Streams the 72-bit set of keys the iterator's map has: two words, then the last
// eight bits as a byte. Reading clears the set first. Returns how many keys are set.
int EdithVariableSet::ReconKeyBitSet(ReconBuffer *buffer, VariableMap::iterator it)
{
    VariableMap::bitset_type *keys = (VariableMap::bitset_type *)it.mpKeys;
    int i = 0;
    unsigned int *word = keys->mWord;
    if (buffer->IsWriting() || buffer->IsCounting()) {
        for (; i < 3; i++, word = &keys->mWord[i]) {
            if (i + 1 == 3)
                buffer->Recon8((s8 *)word, 1);
            else
                buffer->Recon32((int *)word, 1);
        }
    } else {
        keys->reset();
        do {
            if (i + 1 == 3)
                buffer->Recon8((s8 *)word, 1);
            else
                buffer->Recon32((int *)word, 1);
            i++, word = &keys->mWord[i];
        } while (i < 3);
    }
    return keys->count();
}
#endif

// 0x219860. The map of the variables every object of the type shares, or 0.
EdithVariableSet::VariableMap *EdithVariableSet::GetCategoryVariableMap(u16 type)
{
    CategoryMap::iterator it;
    it = s_CategoryVariableMapSet.find(type);
    if (it != s_CategoryVariableMapSet.end())
        return &it.value();
    return 0;
}
