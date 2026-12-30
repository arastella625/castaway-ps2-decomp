// BString2::substr and operator+, apart from the other members because the game inlines
// constructors and the destructor in them that the rest of the code calls.
#include "game/simulator/utility/BString2Ref.h"

inline BString2::BString2() : mRef(&sEmptyString2)
{
    mRef->mRefs++;
}

inline BString2::BString2(const u16 *text, u32 count)
{
    mRef = new (AllocateRef()) basic_string_ref2(text, count);
}

inline BString2::BString2(const u16 *text, u32 count, u32 spare)
{
    mRef = new (AllocateRef()) basic_string_ref2(text, count, count + spare);
}

inline void BString2::operator delete(void *string) { MainHeap()->Free(string); }

inline BString2::~BString2()
{
    if (IsMainHeapInitialized())
        delete_ref();
}

BString2 operator+(const BString2 &string, u16 c)
{
    BString2 sum(string.data(), string.length(), 1);
    string_wchar_baggage::assign(*(sum.point() + string.length()), c);
    sum.mRef->mLength++;
    string_wchar_baggage::assign(*(sum.point() + sum.length()), string_wchar_baggage::eos());
    return sum;
}

BString2 BString2::substr(u32 position, u32 count) const
{
    if (position > length())
        basic_string_ref2::throwrange();
    if (length())
        return BString2(data() + position, count > length() - position ? length() - position : count);
    return BString2();
}
