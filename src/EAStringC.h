#ifndef EASTRINGC_H
#define EASTRINGC_H

#include "AptNativeString.h"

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

    static void *sAptCallbacks; // 0x49F634: Wii type AptUserFunctions
    static void MemInitialize(void *callbacks) { sAptCallbacks = callbacks; }
    static void MemUninitialize() { sAptCallbacks = 0; }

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

    // ChangeBuffer's fourth argument: whether to write the terminator after the new size.
    enum CBPushZero { kCBNoPushZero, kCBPushZero };
    // The tag of the constructor that shares the empty string (Wii __ct(EmptyString)).
    enum EmptyString { kEmptyString };

    // The Wii's small accessors, all inlined on PS2 (EAString.cpp).
    char *GetInternalBuffer() const { return mData->mText; }
    unsigned int GetLength() const { return mData->mSize; }
    unsigned int GetInternalMaxSize() const { return mData->mMaxSize; }
    void SetInternalSize(unsigned int size) { mData->mSize = size; }
    void SetInternalMaxSize(unsigned int size) { mData->mMaxSize = size; }
    void SetInternalRefCount(unsigned int count) { mData->mRefCount = count; }
    void InvalidateHashValue() const { mData->mHash = 0; }
    // A buffer for `size` characters and the terminator, rounded up to words; the header's 8
    // bytes and the terminator are what the 9 in the capacity is.
    void AllocateBuffer(unsigned int size)
    {
        unsigned int bytes = (size + 12) & ~3;
        mData = (StringData *)gpNonGCPoolManager->Allocate(bytes);
        SetInternalRefCount(1);
        SetInternalMaxSize(bytes - 9);
    }
    void Clear(); // 0x3A77B0, inlined in most places

    EAStringC();
    EAStringC(const EAStringC &other);
    EAStringC(const char *text);
    EAStringC(EmptyString)
    {
        mData = &s_EmptyInternalData;
        s_EmptyInternalData.mRefCount++;
    }
    EAStringC(unsigned int size);                    // 0x3B3668: room for size characters, empty
    EAStringC(unsigned int fill, unsigned int size); // 0x3B3708: size copies of fill
    ~EAStringC();

    // Builds the buffer for a C string; the constructor is a call to this (0x364288).
    void InitFromBuffer(const char *text); // 0x3B5168

    EAStringC &operator=(const EAStringC &other);
    EAStringC &operator+=(const EAStringC &other); // 0x3B37D8
    EAStringC &operator+=(const char *text);       // 0x3B38C0

    unsigned int Size() const { return mData->mSize; }
    const char *GetBuffer() const { return mData->mText; }
    const char *c_str() const { return mData->mText; }
    // c_str and the Wii's operator const char *, where the game calls them out of line
    // (AptExtern::objectMemberSet). Names ours, so that c_str can stay inline elsewhere.
    const char *GetCString() const; // 0x3ACF70
    const char *ToCString() const;  // 0x3ACF88
    char operator[](int index) const { return mData->mText[index]; }
    int operator==(const char *text) const;
    int operator!=(const char *text) const;
    // The same test, which the game calls out of line (AptPrototype::objectMemberLookup).
    int Equal(const char *text) const; // 0x3AE148
    // Negative, zero or positive, as stricmp.
    int CompareNoCase(const EAStringC &other) const
    {
        if (mData == other.mData)
            return 0;
        return stricmp(GetBuffer(), other.GetBuffer());
    }
    int operator==(const EAStringC &other) const;
    // The same body inlined, where the game inlines it (AptDisplayListState::findInst); the
    // out-of-line copy is in EAStringC.cpp.
    int EqualInline(const EAStringC &other) const
    {
        unsigned int len = mData->mSize;
        if (len != other.mData->mSize)
            return 0;
        if (mData == other.mData)
            return 1;
        // A result set from 0, not the comparison's value: the game keeps the 1 in a saved
        // register for a movz.
        int result = 0;
        if (memcmp(mData->mText, other.mData->mText, len) == 0)
            result = 1;
        return result;
    }
    // operator=='s own body inlined, where the game inlines it (SetMember): unlike
    // EqualInline, the result is the comparison's value.
    int EqualsInline(const EAStringC &other) const
    {
        unsigned int len = mData->mSize;
        if (len != other.mData->mSize)
            return 0;
        if (mData == other.mData)
            return 1;
        return memcmp(mData->mText, other.mData->mText, len) == 0;
    }
    int NotEqualsInline(const EAStringC &other) const { return !EqualsInline(other); }
    int IsEmpty() const;

    // A hash table's slot keys are strings with no buffer at all (mData 0) until first used.
    int IsValid() const { return mData != 0; }
    void Invalidate()
    {
        DecreaseInternalRefCount(mData);
        mData = 0;
    }
    void IncreaseInternalRefCount() { mData->mRefCount++; }
    // Points a string with no buffer at the empty one.
    void Validate()
    {
        mData = &s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
    // Gives an unused slot key (mData 0) the other's buffer (AptNativeHash::HashSet).
    void Validate(const EAStringC &other)
    {
        mData = other.mData;
        IncreaseInternalRefCount();
    }
    unsigned int GetHashValue() const { return mData->mHash; }
    // Computes the hash the first time (AptNativeHash::Set, Unset, Lookup).
    unsigned int UpdateHashValue() const
    {
        if (mData->mHash == 0)
            CalculateHashValue();
        return mData->mHash;
    }
    // The lengths first, then the buffers, then stricmp.
    int EqualNoCase(const EAStringC &other) const
    {
        if (mData->mSize != other.mData->mSize)
            return 0;
        if (mData == other.mData)
            return 1;
        return stricmp(mData->mText, other.mData->mText) == 0;
    }
    // The same with the result set from 0 (StrictEquals), as EqualInline has it.
    int EqualNoCaseInline(const EAStringC &other) const
    {
        if (mData->mSize != other.mData->mSize)
            return 0;
        if (mData == other.mData)
            return 1;
        int result = 0;
        if (stricmp(mData->mText, other.mData->mText) == 0)
            result = 1;
        return result;
    }
    int EqualNoCase(const char *text) const { return stricmp(mData->mText, text) == 0; }
    // The buffers first, then the hashes, then stricmp (AptNativeHash::HashFindKey).
    int EqualNoCaseHash(const EAStringC &other) const
    {
        if (mData == other.mData)
            return 1;
        if (mData->mHash != other.mData->mHash)
            return 0;
        return stricmp(mData->mText, other.mData->mText) == 0;
    }

    // EAString.cpp, 0x3B3668 to 0x3B534C, in the game's order.
    friend EAStringC operator+(const char *text, const EAStringC &string); // 0x3B39D0
    EAStringC &Duplicate(const EAStringC &other);  // 0x3B3B08: a private copy
    void ReserveSize(unsigned int size);           // 0x3B3B98
    void Reserve(int size) { ReserveSize(size); }
    bool IsEnoughSize(unsigned int size) const;    // 0x3B3BD8
    EAStringC &Append(const char *text, unsigned int count); // 0x3B3BE8: at most count characters
    void Format(const char *format, ...);          // 0x3B3CA0
    void vsFormat(const char *format, char *args); // 0x3B3CE8
    int Find(const char *text, int start) const;   // 0x3B3DA0: -1 if not found
    int Find(char c, int start) const;             // 0x3B3E08
    int Delete(int start, int count);              // 0x3B3E78: returns the new length
    EAStringC Left(int count) const;               // 0x3B3FE0
    EAStringC Mid(int start) const;                // 0x3B40C0
    EAStringC Mid(int start, int count) const;     // 0x3B4190
    EAStringC &MakeLower();                        // 0x3B4268
    // Makes the buffer this string's own with room for newSize characters, keeping copySize of
    // them from offset, and sets the size to finalSize.
    EAStringC &TrimRight(const char *chars);      // 0x3B42C8
    bool EndWithRemove(const char *suffix);        // 0x3B4478
    const char *UTF8_GetBuffer(int index);         // 0x3B4578: the character's first byte
    int UTF8_Size() const;                         // 0x3B45E8: in characters
    EAStringC UTF8_Mid(int start) const;           // 0x3B4630
    EAStringC UTF8_Mid(int start, int count) const; // 0x3B4700
    EAStringC &UTF8_Append(const char *text, int count); // 0x3B4848
    int UTF8_Find(const char *text, int start) const;    // 0x3B4950
    EAStringC &UTF8_MakeLower();                   // 0x3B4A78
    EAStringC &UTF8_MakeUpper();                   // 0x3B4C58
    EAStringC &UTF8_Initialize(int c);             // 0x3B4E38
    void ChangeBuffer(unsigned int newSize, unsigned int offset, unsigned int copySize,
                      CBPushZero pushZero, unsigned int finalSize); // 0x3B4FD8
    void CalculateHashValue() const;               // 0x3B5230: sets mHash

    // Inline on PS2, defined in EAString.cpp (see there for why the order matters).
    static const char *UTF8_GetBuffer(const char *text, int index);
    static int UTF8_GetCharacter(const char *text);
    static const char *UTF8_ReadCharacter(const char *text, int *character); // copy at 0x3B5298
    static int UTF8_GetCharacterSize(const char *text);
    static int UTF8_GetCharacterSize(int c);
    static void UTF8_SetCharacter(char *text, int c);
    void UTF8_SetOneCharacter(int c);
    static u16 CalculateHashValue(const char *text);
};

#endif

// The bodies the game inlines in most places. The game also has an out-of-line copy of each
// (0x364250 to 0x3643B8, called from all over Apt); EAStringC.cpp defines those, so it sets
// EASTRINGC_OUT_OF_LINE to compile them once without the inline twins.
// A file sets EASTRINGC_DEFER_INLINES around headers whose inlines the game compiled before
// these bodies, so that they call the out-of-line copies (AptString::Create), then includes
// this header again for the bodies.
#if !defined(EASTRINGC_OUT_OF_LINE) && !defined(EASTRINGC_DEFER_INLINES) && !defined(EASTRINGC_INLINES)
#define EASTRINGC_INLINES
inline int EAStringC::operator==(const char *text) const
{
    return strcmp(GetBuffer(), text) == 0;
}
inline int EAStringC::operator!=(const char *text) const
{
    return strcmp(GetBuffer(), text) != 0;
}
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

inline void EAStringC::Clear()
{
    DecreaseInternalRefCount(mData);
    mData = &s_EmptyInternalData;
    s_EmptyInternalData.mRefCount++;
}

inline int EAStringC::IsEmpty() const
{
    return mData == &s_EmptyInternalData;
}
#endif
