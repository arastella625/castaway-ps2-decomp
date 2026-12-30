#ifndef GAME_SIMULATOR_CORE2_RELMATRIXIMPL_H
#define GAME_SIMULATOR_CORE2_RELMATRIXIMPL_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B6EF0.
#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core2/RelMatrix.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core2/ReconObject.h"

// Wii: RelInt, one relationship value. A class: SetArraySize builds its 0 through the constructor's
// this pointer, which makes the compiler reload the row's bounds after the store.
class RelInt {
public:
    int mValue; // 0x00

    RelInt() : mValue(0) {}
    RelInt(int value) : mValue(value) {} // Wii: __ct__6RelIntFi
    operator int() const { return mValue; }
    void DoStream(ReconBuffer *buffer, int) { buffer->Recon32(&mValue, 1); }
};

// Wii: RelArray, one key's row: the values, then the key.
struct RelArray {
    eastl::vector<RelInt, eastl::allocator> mValues; // 0x00
    int mKey;                                        // 0x10

    // Wii: __ct__8RelArrayFi, inlined on PS2. The allocator temporary leaves the empty 16 bytes
    // at the bottom of CreateNewArray's frame.
    RelArray() : mValues(eastl::allocator()), mKey(0) {}
    RelArray(int key) : mValues(eastl::allocator()), mKey(key) {}

    // The key from version 1 on, then the values.
    void DoStream(ReconBuffer *buffer, int version); // 0x1DF7C8
    inline void DoStreamInline(ReconBuffer *buffer, int version); // RelMatrixStream.cpp
};

// Wii's name: streams a vector of pointers, any of which can be null. 0x1D4720 for RelArray.
template <class T>
void DoPtrVectorStream(eastl::vector<T *, eastl::allocator> &items, ReconBuffer *buffer, int version);

// Wii: RelMatrixImpl. Its vtable is 0x4B6EF0; the virtuals are RelMatrix's.
class RelMatrixImpl : public RelMatrix {
public:
    eastl::vector<RelArray *, eastl::allocator> mArrays; // 0x04

    // Inline (RelMatrix::CreateInstance); the allocator temporary leaves 16 empty bytes in the
    // caller's frame, as in RelArray's.
    RelMatrixImpl() : mArrays(eastl::allocator()) {}
    ~RelMatrixImpl();
    int Init();
    void CopyTo(RelMatrix &other);
    int GetArraySize(int key);
    void SetArraySize(int key, int size);
    void RemoveArray(int key);
    void Clear();
    int GetValue(int key, int index);
    void SetValue(int key, int index, int value);
    void DoStream(ReconBuffer *buffer, int version); // 0x1B8418
    int CountKeys();
    int GetNthKey(int n);

    RelArray **FindArray(int key); // 0x1DF730, the out-of-line copy
    // FindArray as GetValue inlines it.
    RelArray **FindArrayInline(int key)
    {
        RelArray **it = mArrays.begin();
        while (it != mArrays.end() && (*it)->mKey != key)
            ++it;
        return it;
    }
    void CreateNewArray(int key); // 0x1DF6A8, Wii's name (SetArraySize)
};

#endif
