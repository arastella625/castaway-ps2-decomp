#ifndef EASTRINGC_H
#define EASTRINGC_H

#pragma interface

#include "common/types.h"
#include "common/StringFunctions.h"
#include "AptValueGCAllocator.h"

// Wii: EAStringC (EAString.cpp), Apt's reference-counted string. The object is one pointer to
// a shared buffer; copies share it and the last one out returns it to the non-GC pool. The PS2
// code inlines the reference counting everywhere (AptObject::SetImplementedObjects, AptValue's
// AddRef and Release), which is where these bodies come from.
class EAStringC {
public:
    // Wii: EAStringC::StringData. The sizes come from EAStringC(const char *) (0x3B5168): the
    // buffer is (length + 12) & ~3 bytes, the capacity is that minus 9, and the text starts at 8.
    struct StringData {
        u16 mRefCount; // 0x0
        u16 mSize;     // 0x2: the length without the terminator
        u16 mMaxSize;  // 0x4: the buffer's size is this plus 9
        u16 mHash;     // 0x6: Wii UpdateHashValue; not read yet on PS2
        char mText[4]; // 0x8
    };

    StringData *mData; // 0x0

    // The shared empty string, 0x49F628 (Wii s_EmptyInternalData).
    static StringData s_EmptyInternalData;

    // g++ 2.95 compiles in-class bodies in order and inlines only calls to bodies it has
    // already seen, so the helpers come before the destructor.
    static void DeallocateBuffer(const void *buffer, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate((void *)buffer, size);
    }
    static void DecreaseInternalRefCount(StringData *data)
    {
        if (--data->mRefCount == 0)
            DeallocateBuffer(data, data->mMaxSize + 9);
    }

    EAStringC();
    EAStringC(const EAStringC &other);
    EAStringC(const char *text);
    ~EAStringC();

    // Builds the buffer for a C string; the constructor is a call to this (0x364288).
    void InitFromBuffer(const char *text); // 0x3B5168

    EAStringC &operator=(const EAStringC &other);
    EAStringC &operator+=(const EAStringC &other); // 0x3B37D8
    EAStringC &operator+=(const char *text);       // 0x3B38C0

    unsigned int Size() const { return mData->mSize; }
    const char *GetBuffer() const { return mData->mText; }
    const char *c_str() const { return mData->mText; }
    int operator==(const char *text) const { return strcmp(GetBuffer(), text) == 0; }
    // The same test, which the game calls out of line (AptPrototype::objectMemberLookup).
    int Equal(const char *text) const; // 0x3AE148
    int operator==(const EAStringC &other) const;
    int IsEmpty() const;
};

// The bodies the game inlines in most places. The game also has an out-of-line copy of each
// (0x364250 to 0x3643B8, called from all over Apt); EAStringC.cpp defines those, so it sets
// EASTRINGC_OUT_OF_LINE to compile them once without the inline twins.
#ifndef EASTRINGC_OUT_OF_LINE
inline EAStringC::EAStringC()
{
    mData = &s_EmptyInternalData;
    s_EmptyInternalData.mRefCount++;
}

inline EAStringC::EAStringC(const EAStringC &other)
{
    mData = other.mData;
    mData->mRefCount++;
}

inline EAStringC::EAStringC(const char *text)
{
    InitFromBuffer(text);
}

inline EAStringC::~EAStringC()
{
    DecreaseInternalRefCount(mData);
}

// Takes the other's buffer: count it first, then let go of ours (AptArray::toString).
inline EAStringC &EAStringC::operator=(const EAStringC &other)
{
    other.mData->mRefCount++;
    DecreaseInternalRefCount(mData);
    mData = other.mData;
    return *this;
}

inline int EAStringC::IsEmpty() const
{
    return mData == &s_EmptyInternalData;
}
#endif

#endif
