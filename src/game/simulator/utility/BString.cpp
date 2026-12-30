#include "game/simulator/utility/BString.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"

extern "C" int memcmp(const void *a, const void *b, unsigned int size);
extern "C" void *memmove(void *to, const void *from, unsigned int size);

extern const u16 sEmptyTextWide;      // 0x4BDAB8, name ours
extern const char sEmptyText;         // 0x4BDAB0, name ours
extern basic_string_ref sEmptyString; // 0x5112C0, name ours (Wii: BString::defaultReference)

// Not (u32)-1: the game loads it zero-extended, with lui and ori.
#define BSTRING_NPOS 0xFFFFFFFFUL

// Wii: simple_allocator<char>.
struct BStringAllocator {
    static char *allocate(u32 count) { return count ? (char *)MainHeap()->MallocWrapper(count, 0) : 0; }
    static void deallocate(void *text, u32 count)
    {
        if (count)
            MainHeap()->Free(text);
    }
};

// Wii: string_char_baggage, what the string needs of its characters.
struct string_char_baggage {
    static void assign(char &to, const char &from) { to = from; }
    static char eos() { return 0; }
    static u32 length(const char *text) { return text ? strlen(text) : 0; }
    static int compare(const char *a, const char *b, u32 count) { return memcmp(a, b, count); }
    static void copy(char *to, const char *from, u32 count) { memmove(to, from, count); }
};

// Wii: simple_allocator<basic_string_ref>.
inline void *AllocateRef() { return MainHeap()->MallocWrapper(sizeof(basic_string_ref), 0); }
inline void DeallocateRef(void *ref) { MainHeap()->Free(ref); }

inline const char *BString::data() const { return length() ? mRep->mText : 0; }

inline basic_string_ref::basic_string_ref(const char *text)
{
    if (text)
        mSize = mLength = string_char_baggage::length(text);
    else
        mSize = mLength = 0;
    if (mSize) {
        mText = BStringAllocator::allocate(++mSize);
        string_char_baggage::copy(mText, text, mLength);
        string_char_baggage::assign(mText[mLength], string_char_baggage::eos());
    } else {
        mText = 0;
    }
    mRefs = 1;
}

inline basic_string_ref::basic_string_ref(const char *text, u32 count) : mLength(count), mSize(count)
{
    if (mSize) {
        mText = BStringAllocator::allocate(++mSize);
        string_char_baggage::copy(mText, text, mLength);
        string_char_baggage::assign(mText[mLength], string_char_baggage::eos());
    } else {
        mText = 0;
    }
    mRefs = 1;
}

inline basic_string_ref::basic_string_ref(const BString &other, u32 position, u32 count)
    : mLength(count), mSize(count)
{
    if (mSize) {
        mText = BStringAllocator::allocate(++mSize);
        string_char_baggage::copy(mText, other.data() + position, mLength);
        string_char_baggage::assign(mText[mLength], string_char_baggage::eos());
    } else {
        mText = 0;
    }
    mRefs = 1;
}

inline void BString::delete_ref()
{
    mRep->mRefs--;
    if (mRep->mRefs == 0) {
        mRep->~basic_string_ref();
        DeallocateRef(mRep);
    }
}

inline void basic_string_ref::delete_ptr()
{
    if (mSize) {
        BStringAllocator::deallocate(mText, mSize);
        mSize = 0;
        mText = 0;
    }
}

// The csv's propagated name was BString::delete_ref; the body is a destructor (the deleting
// flag in $a1), and the same bytes as basic_string_ref2's at 0x2614F8.
basic_string_ref::~basic_string_ref()
{
    delete_ptr();
}

void BString::assign_str(const char *text, u32 count)
{
    if (ref_count() > 1 || (count && reserve() < count + 1)) {
        basic_string_ref *ref = new (AllocateRef()) basic_string_ref(text, count);
        delete_ref();
        mRep = ref;
    } else {
        if (count)
            string_char_baggage::copy(point(), text, count);
        if (point())
            string_char_baggage::assign(*(point() + count), string_char_baggage::eos());
    }
    mRep->mLength = count;
}

BString &BString::operator=(const BString &other)
{
    if (this != &other) {
        delete_ref();
        if (other.ref_count() != BSTRING_NPOS)
            (mRep = other.mRep)->mRefs++;
        else
            mRep = new (AllocateRef()) basic_string_ref(other, 0, other.length());
    }
    return *this;
}

BString::BString() : mRep(&sEmptyString) { mRep->mRefs++; }

BString::BString(const char *text) { mRep = new (AllocateRef()) basic_string_ref(text); }

BString::~BString() { delete_ref(); }

BString &BString::operator=(const char *text)
{
    assign_str(text, string_char_baggage::length(text));
    return *this;
}

// The text, or "" when there is none.
const char *BString::c_str() const
{
    const char *text = data();
    return text ? text : &sEmptyText;
}

// compare_str: one-to-one with BString2's. With this string empty, the other's first character
// is all that is read.
inline int BString::compare_str(u32 position, const char *text, u32 textCount, u32 count) const
{
    if (position > length())
        basic_string_ref::throwrange();
    if (count > textCount)
        count = textCount;
    if (length() == 0)
        return text ? string_char_baggage::eos() - *text : string_char_baggage::eos();
    int result = string_char_baggage::compare(data() + position, text, count);
    if (result)
        return result;
    return length() - position - textCount;
}

int BString::compare(const BString &other, u32 position, u32 count) const
{
    u32 compared = count > length() - position ? length() - position : count;
    return compare_str(position, other.data(), other.length(), compared);
}

bool BString::operator==(const BString &other) const { return compare(other, 0, BSTRING_NPOS) == 0; }

BString &BString::assignDebug(const u16 *text)
{
    text = text ? text : &sEmptyTextWide;
    u32 size = ewcslen(text) + 1;
    char *narrow = new char[size];
    CopyWStringToCharStr(text, narrow, size);
    assign_str(narrow, narrow ? strlen(narrow) : 0);
    delete[] narrow;
    return *this;
}

// Last, so that they are called above and never inlined, as BString2's are.
int BString::length() const { return mRep->mLength; }
u32 BString::reserve() const { return mRep->mSize; }
