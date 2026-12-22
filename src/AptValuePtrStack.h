#ifndef APTVALUEPTRSTACK_H
#define APTVALUEPTRSTACK_H

#include "AptValue.h"
#include "AptValueGCAllocator.h"

#define APTVALUEPTRSTACK_H_FILE APT_SOURCE_DIR "_AptValuePtrStack.h"

// Wii: AptValuePtrStack<T> (_AptValuePtrStack.h), a stack of counted pointers that owns its
// memory. All inlined on PS2.
template <class T> class AptValuePtrStack {
public:
    int mSize;     // 0x0
    int mCapacity; // 0x4
    T **mData;     // 0x8

    AptValuePtrStack(int capacity)
    {
        mSize = 0;
        mCapacity = capacity;
        mData = 0;
        mData = (T **)gpNonGCPoolManager->Allocate(mCapacity * sizeof(T *));
    }
    ~AptValuePtrStack()
    {
        if (mData)
            gpNonGCPoolManager->Deallocate(mData, mCapacity * sizeof(T *));
    }
    void init(int capacity)
    {
        mCapacity = capacity;
        mData = (T **)gpNonGCPoolManager->Allocate(mCapacity * sizeof(T *));
    }
    void shutdown()
    {
        if (mData)
            gpNonGCPoolManager->Deallocate(mData, mCapacity * sizeof(T *));
        mCapacity = 0;
        mSize = 0;
        mData = 0;
    }
    int size() { return mSize; }
    T *top() { return mData[mSize - 1]; }
    // Counts down from the top: 0 is the last one pushed.
    T *at(int index) { return mData[mSize - index - 1]; }
    void push(T *value)
    {
        mData[mSize++] = value;
        value->AddRef(__PRETTY_FUNCTION__, APTVALUEPTRSTACK_H_FILE, 0x78);
    }
    void pop()
    {
        mData[mSize - 1]->Release(__PRETTY_FUNCTION__, APTVALUEPTRSTACK_H_FILE, 0x7E);
        mSize--;
    }
};

#endif
