#include "game/simulator/utility/BString2Ref.h"

// length() and reserve() are defined last, and so never inlined: the game calls them everywhere.
// The calls whose result is dropped are what is left of range checks, whose throwrange is empty.

inline void BString2::operator delete(void *string) { MainHeap()->Free(string); }

inline void BString2::unique()
{
    if (ref_count() > 1) {
        basic_string_ref2 *ref = new (AllocateRef()) basic_string_ref2(data(), length(), length());
        delete_ref();
        mRef = ref;
    }
}

void BString2::assign_str(const u16 *text, u32 count)
{
    if (count == BSTRING2_NPOS)
        basic_string_ref2::throwlength();
    if (ref_count() > 1 || (count && reserve() < count + 1)) {
        basic_string_ref2 *ref = new (AllocateRef()) basic_string_ref2(text, count);
        delete_ref();
        mRef = ref;
    } else {
        if (count)
            string_wchar_baggage::copy(point(), text, count);
        if (point())
            string_wchar_baggage::assign(*(point() + count), string_wchar_baggage::eos());
    }
    mRef->mLength = count;
}

void BString2::append_str(const u16 *text, u32 count)
{
    if (length() >= BSTRING2_NPOS - count)
        basic_string_ref2::throwlength();
    if (ref_count() > 1 || count + 1 > reserve() - length()) {
        basic_string_ref2 *ref =
            new (AllocateRef()) basic_string_ref2(data(), length(), length() + count);
        delete_ref();
        mRef = ref;
    }
    if (count) {
        string_wchar_baggage::copy(point() + length(), text, count);
        string_wchar_baggage::assign(*(point() + length() + count), string_wchar_baggage::eos());
    }
    mRef->mLength += count;
}

// Takes `count` characters at `position` out and puts the text in their place.
void BString2::replace_str(u32 count, u32 position, const u16 *text, u32 textCount)
{
    if (position > length())
        basic_string_ref2::throwrange();
    if (length() - count >= BSTRING2_NPOS - textCount)
        basic_string_ref2::throwlength();
    if (ref_count() > 1 || reserve() < length() + textCount + 1 - count) {
        basic_string_ref2 *ref = new (AllocateRef())
            basic_string_ref2(data(), position, length() + textCount - count);
        string_wchar_baggage::copy(ref->mText + position + textCount, data() + position + count,
                                   length() - position - count);
        string_wchar_baggage::assign(*(ref->mText + length() + textCount - count),
                                     string_wchar_baggage::eos());
        ref->mLength = length();
        delete_ref();
        mRef = ref;
    } else {
        if (textCount < count) {
            string_wchar_baggage::copy(point() + position + textCount, data() + position + count,
                                       length() - position - count);
        } else {
            for (u32 i = length() - position - count; i > 0; i--)
                string_wchar_baggage::assign(*(point() + position + textCount + i - 1),
                                             *(data() + position + count + i - 1));
        }
        string_wchar_baggage::assign(*(point() + length() + textCount - count),
                                     string_wchar_baggage::eos());
    }
    if (textCount)
        string_wchar_baggage::copy(point() + position, text, textCount);
    mRef->mLength += textCount - count;
}

BString2::BString2(const BString2 &other, u32 position, u32 count)
{
    if (position > other.length())
        basic_string_ref2::throwrange();
    if (count > other.length() - position)
        count = other.length() - position;
    if (count == other.length() && other.ref_count() != BSTRING2_NPOS)
        (mRef = other.mRef)->mRefs++;
    else
        mRef = new (AllocateRef()) basic_string_ref2(other, position, count);
}

BString2::BString2(const u16 *text)
{
    mRef = new (AllocateRef()) basic_string_ref2(text);
}

BString2 &BString2::operator=(const BString2 &other)
{
    if (this != &other) {
        delete_ref();
        if (other.ref_count() != BSTRING2_NPOS)
            (mRef = other.mRef)->mRefs++;
        else
            mRef = new (AllocateRef()) basic_string_ref2(other, 0, other.length());
    }
    return *this;
}

BString2 &BString2::erase(u32 position, u32 count)
{
    if (position > length())
        basic_string_ref2::throwrange();
    u32 erased = count > length() - position ? length() - position : count;
    if (ref_count() > 1) {
        basic_string_ref2 *ref = new (AllocateRef()) basic_string_ref2(data(), position, length());
        string_wchar_baggage::copy(ref->mText + position, data() + position + erased,
                                   length() - erased - position);
        ref->mLength = length() - erased;
        delete_ref();
        mRef = ref;
    } else if (erased == length()) {
        mRef->mLength = 0;
    } else if (erased) {
        string_wchar_baggage::copy(point() + position, data() + position + erased,
                                   length() - erased - position);
        mRef->mLength -= erased;
    }
    if (point())
        string_wchar_baggage::assign(*(point() + length()), string_wchar_baggage::eos());
    return *this;
}

// BUG: a shorter replacement gets extra room and a longer one gets none, so with a new buffer
// replace writes past its end. The test is the wrong way round; the Wii code does the same.
static inline u32 BufferSize(u32 size, u32 replaced, u32 repeat)
{
    if (repeat < replaced)
        size += replaced - repeat;
    return size;
}

BString2 &BString2::replace(u32 position, u32 count, u16 c, u32 repeat)
{
    if (position > length())
        basic_string_ref2::throwrange();
    u32 replaced = count > length() - position ? length() - position : count;
    if (length() - replaced >= BSTRING2_NPOS - repeat)
        basic_string_ref2::throwlength();
    if (repeat == 0) {
        return erase(position, count);
    } else {
        u32 i;
        if (ref_count() > 1 || reserve() < length() - replaced + repeat + 1) {
            basic_string_ref2 *ref = new (AllocateRef()) basic_string_ref2(
                data(), position, BufferSize(length(), replaced, repeat));
            if (repeat < replaced) {
                string_wchar_baggage::copy(ref->mText + position + repeat,
                                           data() + position + replaced,
                                           length() - position - replaced);
            } else {
                for (i = length() - replaced - position; i > 0; i--)
                    string_wchar_baggage::assign(*(ref->mText + position + repeat + i - 1),
                                                 *(data() + position + replaced + i - 1));
            }
            string_wchar_baggage::assign(*(ref->mText + repeat + length() - replaced),
                                         string_wchar_baggage::eos());
            ref->mLength = length();
            delete_ref();
            mRef = ref;
        } else {
            if (repeat < replaced) {
                string_wchar_baggage::copy(point() + position + repeat,
                                           data() + position + replaced,
                                           length() - position - replaced);
            } else {
                for (i = length() - replaced - position; i > 0; i--)
                    string_wchar_baggage::assign(*(point() + position + repeat + i - 1),
                                                 *(data() + position + replaced + i - 1));
            }
            string_wchar_baggage::assign(*(point() + repeat + length() - replaced),
                                         string_wchar_baggage::eos());
        }
        for (i = 0; i < repeat; i++)
            string_wchar_baggage::assign(*(point() + position + i), c);
        mRef->mLength += repeat - replaced;
    }
    return *this;
}

u16 &BString2::operator[](u32 position)
{
    if (position >= length())
        basic_string_ref2::throwrange();
    unique();
    return *(point() + position);
}

// Compares from the end of the text backwards. A mismatch looks for the next place where the
// character that differed stands.
inline u32 BString2::find_str(u32 position, const u16 *text, u32 count) const
{
    u32 at = position;
    if (length() == 0 || count == 0)
        return BSTRING2_NPOS;
    while (length() - at >= count) {
        u32 place;
        for (place = 0; place < count; place++) {
            if (string_wchar_baggage::ne(*(text + count - 1 - place),
                                         *(data() + at + (count - 1 - place))))
                break;
        }
        if (place == count)
            return at;
        u32 next = find(*(text + count - 1 - place), at + (count - place));
        if (next == BSTRING2_NPOS)
            return BSTRING2_NPOS;
        at = next - (count - place - 1);
    }
    return BSTRING2_NPOS;
}

u32 BString2::find(const BString2 &other, u32 position) const
{
    return find_str(position, other.data(), other.length());
}

u16 BString2::get_at(u32 position) const
{
    if (position >= length())
        basic_string_ref2::throwrange();
    return *(data() + position);
}

u16 BString2::operator[](u32 position) const
{
    if (position < length())
        return *(data() + position);
    return string_wchar_baggage::eos();
}

basic_string_ref2::~basic_string_ref2()
{
    delete_ptr();
}

BString2::BString2() : mRef(&sEmptyString2)
{
    mRef->mRefs++;
}

BString2::BString2(const u16 *text, u32 count)
{
    mRef = new (AllocateRef()) basic_string_ref2(text, count);
}

// Strings may outlive the heap at exit.
BString2::~BString2()
{
    if (IsMainHeapInitialized())
        delete_ref();
}

BString2 &BString2::operator=(const u16 *text)
{
    assign_str(text, string_wchar_baggage::length(text));
    return *this;
}

BString2 &BString2::operator+=(const BString2 &other)
{
    append_str(other.data(), other.length());
    return *this;
}

BString2 &BString2::operator+=(const u16 *text)
{
    append_str(text, string_wchar_baggage::length(text));
    return *this;
}

BString2 &BString2::append(const BString2 &other, u32 position, u32 count)
{
    if (position > other.length())
        basic_string_ref2::throwrange();
    append_str(other.data() + position,
               count > other.length() - position ? other.length() - position : count);
    return *this;
}

BString2 &BString2::append(const u16 *text)
{
    append_str(text, string_wchar_baggage::length(text));
    return *this;
}

BString2 &BString2::assign(const BString2 &other, u32 position, u32 count)
{
    if (position > other.length())
        basic_string_ref2::throwrange();
    if (count > other.length() - position)
        count = other.length() - position;
    if (count == other.length() && other.ref_count() != BSTRING2_NPOS) {
        delete_ref();
        (mRef = other.mRef)->mRefs++;
    } else {
        assign_str(other.data() + position, count);
    }
    return *this;
}

BString2 &BString2::assign(const u16 *text)
{
    assign_str(text, string_wchar_baggage::length(text));
    return *this;
}

BString2 &BString2::replace(u32 position, u32 count, const BString2 &other, u32 otherPosition,
                            u32 otherCount)
{
    if (otherPosition > other.length())
        basic_string_ref2::throwrange();
    u32 length1 = count > length() - position ? length() - position : count;
    u32 length2 = otherCount > other.length() - otherPosition ? other.length() - otherPosition
                                                              : otherCount;
    replace_str(length1, position, other.data() + otherPosition, length2);
    return *this;
}

BString2 &BString2::replace(u32 position, u32 count, const u16 *text)
{
    u32 replaced = count > length() - position ? length() - position : count;
    replace_str(replaced, position, text, string_wchar_baggage::length(text));
    return *this;
}

const u16 *BString2::c_str() const
{
    const u16 *text = data();
    if (text)
        return text;
    return &sEmptyText2;
}

u32 BString2::find(u16 c, u32 position) const
{
    while (position < length() && string_wchar_baggage::ne(*(data() + position), c))
        position++;
    return position < length() ? position : BSTRING2_NPOS;
}

inline int BString2::compare_str(u32 position, const u16 *text, u32 textCount, u32 count) const
{
    if (position > length())
        basic_string_ref2::throwrange();
    if (count > textCount)
        count = textCount;
    if (length() == 0)
        return text ? string_wchar_baggage::eos() - *text : string_wchar_baggage::eos();
    int result = string_wchar_baggage::compare(data() + position, text, count);
    if (result)
        return result;
    return length() - position - textCount;
}

int BString2::compare(const BString2 &other, u32 position, u32 count) const
{
    u32 compared = count > length() - position ? length() - position : count;
    return compare_str(position, other.data(), other.length(), compared);
}

// The other compare from the start, inlined.
bool operator==(const BString2 &a, const BString2 &b)
{
    u32 count = BSTRING2_NPOS;
    u32 compared = count > a.length() ? a.length() : count;
    return a.compare_str(0, b.data(), b.length(), compared) == 0;
}

int BString2::compare(const u16 *text, u32 position) const
{
    u32 compared = length() - position;
    return compare_str(position, text, string_wchar_baggage::length(text), compared);
}

BString2 &BString2::assignDebug(const char *text)
{
    text = text ? text : &sEmptyText;
    u32 size = strlen(text) + 1;
    u16 *wide = new u16[size];
    CopyCharStrToWString(text, wide, size);
    assign_str(wide, string_wchar_baggage::length(wide));
    delete[] wide;
    return *this;
}

int BString2::length() const { return mRef->mLength; }
u32 BString2::reserve() const { return mRef->mSize; }
