#include "game/simulator/utility/BString.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"

extern const u16 sEmptyTextWide; // 0x4BDAB8, name ours

// Wii: simple_allocator<char>.
struct BStringAllocator {
    static void deallocate(void *text, u32 count)
    {
        if (count)
            MainHeap()->Free(text);
    }
};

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
