#ifndef APTSTRINGVECTOR_H
#define APTSTRINGVECTOR_H

#include "common/types.h"

// Wii: EA::String::DefaultPolicy, the parts of EA's string class that a user can replace.
struct DefaultPolicy {
    // Empty in both builds.
    static void Assert(bool, const char *) {}

    // Copies from the back, so that the ranges may overlap.
    template <class From, class To> static To Move(From first, From last, To to)
    {
        int count = last - first;
        to += count;
        --to;
        --last;
        while (count--) {
            *to = *last;
            --last;
            --to;
        }
        return to;
    }
};

// Wii: StringAsVectorPolicy, for strings whose characters are objects.
struct StringAsVectorPolicy : public DefaultPolicy {
    static float GrowthFactor() { return 2.0f; }

    // data 0: a new array; newLength 0: frees data. Otherwise moves what fits to a new array.
    template <class T> static T *ReAlloc(const T *data, int length, int newLength)
    {
        T *result = 0;
        if (!data)
            return new T[newLength];
        if (newLength) {
            result = new T[newLength];
            int count = newLength < length ? newLength : length;
            T *to = result;
            const T *from = data;
            while (count--)
                *to++ = *from++;
        }
        delete[] (T *)data;
        return result;
    }

    template <class From, class To> static To Copy(From first, From last, To to)
    {
        while (first != last)
            *to++ = *first++;
        return to;
    }
};

// The body of Insert. Its first call is inlined and the call to itself is not; the
// game's copies are written as specializations in AptStringVectorInsert.cpp, because the
// verifier doesn't read a template's link-once sections.
#define APTSTRINGVECTOR_INSERT(T)                                                                  \
    {                                                                                              \
        int count = last - first;                                                                  \
        DefaultPolicy::Assert(count >= 0, "Invalid range");                                        \
        if (count) {                                                                               \
            int length = mLength + count;                                                          \
            if (length < Capacity()) {                                                             \
                if (at == End()) {                                                                 \
                    T *to = mData + mLength;                                                       \
                    StringAsVectorPolicy::Copy(first, last, to);                                   \
                    mData[length] = T();                                                           \
                } else {                                                                           \
                    DefaultPolicy::Move(at, End(), mData + (at - Begin()) + count);                \
                    StringAsVectorPolicy::Copy(first, last, at);                                   \
                    mData[length] = T();                                                           \
                }                                                                                  \
                mLength = length;                                                                  \
            } else {                                                                               \
                int capacity = (int)(Capacity() * StringAsVectorPolicy::GrowthFactor());           \
                if (capacity < length)                                                             \
                    capacity = length;                                                             \
                int offset = at - Begin();                                                         \
                Reserve(capacity);                                                                 \
                Insert(first, last, Begin() + offset);                                             \
            }                                                                                      \
        }                                                                                          \
    }

// Wii: EA::String::BasicString<StringAsVectorEncoding<T>, StringAsVectorPolicy>, EA's string
// used as a vector: up to two elements live in the object, more in an array of their own. The
// functions are the Wii's, which keeps them all out of line; the last element of the array is
// always an empty one, a string's terminator.
template <class T> class AptStringVector {
public:
    // Wii: DbgIteratorBase and DbgIterator, an iterator that knows its range to check itself.
    class DbgIterator;
    class DbgIteratorBase {
    public:
        T *mPtr;   // 0x0
        T *mBegin; // 0x4
        T *mEnd;   // 0x8

        DbgIteratorBase(T *ptr, T *begin, T *end) : mPtr(ptr), mBegin(begin), mEnd(end) {}
        void Validate() const
        {
            DefaultPolicy::Assert(mPtr >= mBegin && mPtr < mEnd, "Iterator out of range");
        }
        void AssertSameRange(const DbgIteratorBase &other) const
        {
            DefaultPolicy::Assert(mBegin == other.mBegin && mEnd == other.mEnd, "Different ranges");
        }
        DbgIterator &operator++()
        {
            ++mPtr;
            return *(DbgIterator *)this;
        }
        DbgIterator operator++(int)
        {
            DbgIterator old(*(DbgIterator *)this);
            ++mPtr;
            return old;
        }
        DbgIterator &operator--()
        {
            --mPtr;
            return *(DbgIterator *)this;
        }
        DbgIterator operator+(int count) const { return DbgIterator(mPtr + count, mBegin, mEnd); }
        int operator-(const DbgIteratorBase &other) const
        {
            AssertSameRange(other);
            return mPtr - other.mPtr;
        }
        bool operator==(const DbgIterator &other) const
        {
            AssertSameRange(other);
            return mPtr == other.mPtr;
        }
        bool operator!=(const DbgIterator &other) const
        {
            AssertSameRange(other);
            return mPtr != other.mPtr;
        }
    };
    class DbgIterator : public DbgIteratorBase {
    public:
        DbgIterator(T *ptr, T *begin, T *end) : DbgIteratorBase(ptr, begin, end) {}
        T &operator*() const
        {
            Validate();
            return *mPtr;
        }
        T *operator->() const
        {
            Validate();
            return mPtr;
        }
    };
    class DbgIteratorFactory {
    public:
        T *mBegin; // 0x0
        T *mEnd;   // 0x4

        DbgIteratorFactory(T *begin, T *end) : mBegin(begin), mEnd(end) {}
        DbgIterator Begin() { return DbgIterator(mBegin, mBegin, mEnd); }
        DbgIterator End() { return DbgIterator(mEnd, mBegin, mEnd); }
    };

    int mLength;   // 0x0
    int mCapacity; // 0x4
    T *mData;      // 0x8: mLocal until it grows
    T mLocal[2];   // 0xC

    AptStringVector() : mLength(0), mCapacity(0), mData(mLocal) {}
    ~AptStringVector()
    {
        if (!DoingSmallStringOptimization())
            ReAlloc(mData, 0, 0);
    }

    int Size() const { return mLength; }
    int Capacity() const { return mCapacity; }
    void Capacity(int capacity) { mCapacity = capacity; }
    DbgIterator Begin() { return DbgIteratorFactory(mData, mData + mLength).Begin(); }
    DbgIterator End() { return DbgIteratorFactory(mData, mData + mLength).End(); }

    void Reserve(int capacity)
    {
        if (capacity > Capacity()) {
            if (capacity <= 1) {
                Capacity(capacity);
            } else {
                T *data = ReAlloc(0, 0, capacity + 1);
                StringAsVectorPolicy::Copy(Begin(), End(), data);
                Capacity(capacity);
                if (!DoingSmallStringOptimization())
                    ReAlloc(mData, 0, 0);
                mData = data;
                mData[mLength] = T();
            }
        }
    }

    template <class From> void Insert(const From &first, const From &last, const DbgIterator &at)
    APTSTRINGVECTOR_INSERT(T)

    // Trades contents; elements held in the objects themselves are copied through a third array.
    void Swap(AptStringVector &other)
    {
        int length = other.mLength;
        other.mLength = mLength;
        mLength = length;
        int capacity = other.Capacity();
        other.Capacity(Capacity());
        Capacity(capacity);
        bool local = DoingSmallStringOptimization();
        bool otherLocal = other.DoingSmallStringOptimization();
        T *data = mData;
        T *otherData = other.mData;
        if (otherLocal)
            mData = mLocal;
        else
            mData = otherData;
        if (local)
            other.mData = other.mLocal;
        else
            other.mData = data;
        if (otherLocal || local) {
            T saved[2];
            saved[1] = T();
            StringAsVectorPolicy::Copy(mLocal, mLocal + 2, saved);
            StringAsVectorPolicy::Copy(other.mLocal, other.mLocal + 2, mLocal);
            StringAsVectorPolicy::Copy(saved, saved + 2, other.mLocal);
        }
    }
    void PushBack(const T &value)
    {
        const T *first = &value;
        const T *last = &value + 1;
        Insert(first, last, End());
    }

private:
    bool DoingSmallStringOptimization() const { return mData == mLocal; }
    static T *ReAlloc(const T *data, int length, int newLength)
    {
        return StringAsVectorPolicy::ReAlloc(data, length, newLength);
    }
};

#endif
