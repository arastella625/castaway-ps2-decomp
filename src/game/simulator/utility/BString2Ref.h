#ifndef GAME_SIMULATOR_UTILITY_BSTRING2REF_H
#define GAME_SIMULATOR_UTILITY_BSTRING2REF_H

#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/ewcs.h"
#include "common/eastl.h"
#include "common/StringFunctions.h"
#include "game/simulator/utility/BString2.h"

extern "C" void *memmove(void *to, const void *from, unsigned int size);
extern "C" int memcmp(const void *a, const void *b, unsigned int size);

// Not (u32)-1: the game loads it zero-extended, with lui and ori.
#define BSTRING2_NPOS 0xFFFFFFFFUL

// Wii: string_wchar_baggage, what the string needs of its characters.
struct string_wchar_baggage {
    static void assign(u16 &to, const u16 &from) { to = from; }
    static bool ne(const u16 &a, const u16 &b) { return a != b; }
    static u16 eos() { return 0; }
    static u32 length(const u16 *text) { return text ? ewcslen(text) : 0; }
    static void copy(u16 *to, const u16 *from, u32 count) { memmove(to, from, count * sizeof(u16)); }
    static int compare(const u16 *a, const u16 *b, u32 count) { return memcmp(a, b, count * sizeof(u16)); }
};

// Wii: simple_allocator2<unsigned short>.
struct BString2Allocator {
    static u16 *allocate(u32 count)
    {
        return count ? (u16 *)MainHeap()->MallocWrapper(count * sizeof(u16), 0) : 0;
    }
    static void deallocate(void *text, u32 count)
    {
        if (count)
            MainHeap()->Free(text);
    }
};

// Wii: basic_string_ref2, the counted text. The sizes leave out the terminator in mLength and
// count it in mSize. Field names ours.
class basic_string_ref2 {
public:
    u16 *mText;  // 0x00
    u32 mLength; // 0x04
    u32 mSize;   // 0x08  0 for no buffer
    u32 mRefs;   // 0x0c

    basic_string_ref2() { mRefs++; } // the shared empty one
    inline basic_string_ref2(const BString2 &other, u32 position, u32 count);
    basic_string_ref2(const u16 *text, u32 count, u32 size)
    {
        mSize = size;
        mLength = count;
        if (mSize) {
            mText = BString2Allocator::allocate(++mSize);
            if (mLength) {
                string_wchar_baggage::copy(mText, text, mLength);
                string_wchar_baggage::assign(mText[mLength], string_wchar_baggage::eos());
            }
        } else {
            mText = 0;
        }
        mRefs = 1;
    }
    basic_string_ref2(const u16 *text, u32 count) : mLength(count), mSize(count)
    {
        if (mSize) {
            mText = BString2Allocator::allocate(++mSize);
            string_wchar_baggage::copy(mText, text, mLength);
            string_wchar_baggage::assign(mText[mLength], string_wchar_baggage::eos());
        } else {
            mText = 0;
        }
        mRefs = 1;
    }
    basic_string_ref2(const u16 *text)
    {
        if (text)
            mSize = mLength = string_wchar_baggage::length(text);
        else
            mSize = mLength = 0;
        if (mSize) {
            mText = BString2Allocator::allocate(++mSize);
            string_wchar_baggage::copy(mText, text, mLength);
            string_wchar_baggage::assign(mText[mLength], string_wchar_baggage::eos());
        } else {
            mText = 0;
        }
        mRefs = 1;
    }
    ~basic_string_ref2(); // 0x2614F8

    void delete_ptr()
    {
        if (mSize) {
            BString2Allocator::deallocate(mText, mSize);
            mSize = 0;
            mText = 0;
        }
    }
    static void throwlength() {}
    static void throwrange() {}
};

// Wii: simple_allocator2<basic_string_ref2> and the placement new.
inline void *AllocateRef() { return MainHeap()->MallocWrapper(sizeof(basic_string_ref2), 0); }
inline void DeallocateRef(void *ref) { MainHeap()->Free(ref); }

// Wii: EAHeap::IsInitialized, the allocator's first word.
inline bool IsMainHeapInitialized() { return MainHeap()->field_0x0 != 0; }

extern const char sEmptyText; // 0x4BDAB0, name ours
extern const u16 sEmptyText2; // 0x4BDAC0, name ours
extern basic_string_ref2 sEmptyString2; // 0x5112D8, name ours

inline const u16 *BString2::data() const { return length() ? mRef->mText : 0; }
inline u16 *BString2::point() const { return mRef->mText; }
inline u32 BString2::ref_count() const { return mRef->mRefs; }

inline void BString2::delete_ref()
{
    mRef->mRefs--;
    if (mRef->mRefs == 0) {
        mRef->~basic_string_ref2();
        DeallocateRef(mRef);
    }
}

inline basic_string_ref2::basic_string_ref2(const BString2 &other, u32 position, u32 count)
    : mLength(count), mSize(count)
{
    if (mSize) {
        mText = BString2Allocator::allocate(++mSize);
        string_wchar_baggage::copy(mText, other.data() + position, mLength);
        string_wchar_baggage::assign(mText[mLength], string_wchar_baggage::eos());
    } else {
        mText = 0;
    }
    mRefs = 1;
}

#endif
