#ifndef BASE_CORE_TARRAY_H
#define BASE_CORE_TARRAY_H

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"

// EA's growing array. Wii keeps Construct, Destruct, Copy and CopyReverse as functions of their
// own; PS2 inlines them, and a loop that does nothing is left where T has no constructor or
// destructor. Every copy the game has needs an explicit specialization (base/core/TArray.cpp),
// so the bodies are in the inline functions they call.
class TArrayDefaultAllocator {
public:
    static void *Allocate(unsigned long size) { return MainHeap()->MallocWrapper(size, 0); }
    static void Free(void *block) { MainHeap()->Free(block); }
};

template <class T, class Allocator> class TArray {
public:
    T *mData;      // 0x0
    int mCount;    // 0x4
    int mCapacity; // 0x8

    TArray();
    ~TArray();
    // Wii: __as__, out of line (EShader::Create copies the passes with it, 0x40C970).
    TArray &operator=(const TArray &other);
    inline TArray &AssignBody(const TArray &other)
    {
        SetSize(other.mCount, 0);
        Copy(mData, other.mData, other.mCount);
        return *this;
    }
    void Add(const T &item);
    void Insert(const T *items, int position, int count);
    void SetSize(int count, int capacity);
    void FreeAll();
    int Search(const T &item) const; // Wii's name: the index, or -1
    void RemoveAll(); // Wii's name: frees the items, and the array is empty again
    void DeleteAll(); // an array of pointers: each is deleted (ISimsObjectModelType.cpp)
    void SafeDeleteAll(); // an array of EStorable pointers: each is deleted through the first slot

    // Our names. PS2 takes the array's address before it reads the count
    // (EFileSystem::RegisterFileCreator), the sign of an inlined member.
    inline int GetCount() const { return mCount; }
    inline T &operator[](int index) { return mData[index]; }
    inline const T &operator[](int index) const { return mData[index]; }

    inline void Init()
    {
        mData = 0;
        mCapacity = 0;
        mCount = 0;
    }

    // Our name. EShaderRenderPassDef's copy asks for a block aligned to 16 (TArray.cpp).
    static inline T *AllocateItems(int capacity) { return (T *)Allocator::Allocate(capacity * sizeof(T)); }

    static inline void Construct(T *item, int count)
    {
        while (count--)
            new ((void *)item++) T;
    }

    static inline void Destruct(T *item, int count)
    {
        while (count--)
            (item++)->~T();
    }

    static inline void Copy(T *to, const T *from, int count)
    {
        while (count--)
            *to++ = *from++;
    }

    static inline void CopyReverse(T *to, const T *from, int count)
    {
        from += count - 1;
        to += count - 1;
        while (count--)
            *to-- = *from--;
    }

    inline void Deallocate() { DeallocateBody(); }

    inline void DeallocateBody()
    {
        Destruct(mData, mCount);
        Allocator::Free(mData);
        Init();
    }

    static inline void SafeDelete(T *item, int count)
    {
        while (count--)
            (*item++)->SafeDelete();
    }

    static inline void Delete(T *item, int count)
    {
        while (count--)
            delete *item++;
    }

    inline void DeleteAllBody()
    {
        Delete(mData, mCount);
        DeallocateBody();
    }

    inline void SafeDeleteAllBody()
    {
        SafeDelete(mData, mCount);
        DeallocateBody();
    }

    inline void SetSizeBody(int count, int capacity)
    {
        if (capacity == 0)
            capacity = count;
        int oldCount = mCount;
        if (count < oldCount)
            Destruct(mData + count, oldCount - count);
        if (capacity == 0) {
            Allocator::Free(mData);
            Init();
        } else if (mCapacity == capacity) {
            mCount = count;
        } else {
            T *data = AllocateItems(capacity);
            if (data) {
                if (mData) {
                    int kept = mCount < count ? mCount : count;
                    Construct(data, kept);
                    Copy(data, mData, kept);
                    Destruct(mData, mCount);
                    Allocator::Free(mData);
                }
                mData = data;
                mCount = count;
                mCapacity = capacity;
            }
        }
        if (count > oldCount)
            Construct(mData + oldCount, count - oldCount);
    }

    inline int SearchBody(const T &item) const
    {
        for (int i = 0; i < mCount; i++) {
            if (mData[i] == item)
                return i;
        }
        return -1;
    }

    inline void InsertBody(const T *items, int position, int count)
    {
        int oldCount = mCount;
        int newCount = oldCount + count;
        if (newCount > mCapacity) {
            int capacity = 1;
            while (capacity < newCount)
                capacity <<= 1;
            SetSize(newCount, capacity);
        } else {
            mCount = newCount;
            Construct(mData + oldCount, newCount - oldCount);
        }
        if (position != oldCount)
            CopyReverse(mData + position + count, mData + position, oldCount - position);
        Copy(mData + position, items, count);
    }
};

#endif
