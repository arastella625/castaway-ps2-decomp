#include "base/core/EFixedString.h"
#include "common/eastl.h"

void EFixedString::Init(void *buffer, int size, bool unused)
{
    mText = (char *)buffer;
    mSize = size;
    *(char *)buffer = 0;
}

EFixedString::~EFixedString()
{
}

static inline EFixedString &MakeCopyInline(EFixedString &to, const char *text)
{
    if (!text)
        text = _fixedStringNull;
    int length = strlen(text) + 1;
    if (length <= to.mSize) {
        memcpy(to.mText, text, length);
    } else {
        memcpy(to.mText, text, to.mSize - 1);
        to.mText[to.mSize - 1] = 0;
    }
    return to;
}

EFixedString &EFixedString::MakeCopy(const char *text)
{
    return MakeCopyInline(*this, text);
}

EFixedString &EFixedString::MakeUpper()
{
    for (char *p = mText; *p; p++) {
        if (*p >= 'a' && *p <= 'z')
            *p -= 0x20;
    }
    return *this;
}

// The position of the text in this string, or -1.
int EFixedString::FindNoCase(const char *text) const
{
    int length = strlen(text);
    int last = strlen(mText) - length;
    for (int start = 0; start <= last; start++) {
        bool found = true;
        for (int i = 0; i < length; i++) {
            if (!CharsEqualNoCase(mText[start + i], text[i])) {
                found = false;
                break;
            }
        }
        if (found)
            return start;
    }
    return -1;
}

// Takes every `c` out, using `result` as the workspace; nothing happens when there is none.
void EFixedString::Remove(EFixedString &result, char c)
{
    if (Find(c) != -1) {
        char *to = result.mText;
        for (const char *from = mText; *from; from++) {
            if (*from != c)
                *to++ = *from;
        }
        *to = 0;
        MakeCopy(result.mText);
    }
}

void EFixedString::ExtractExtension(EFixedString &result) const
{
    int dot = FindLast('.');
    int slash = FindLast('\\');
    if (dot == -1 || dot < slash) {
        result.mText[0] = 0;
    } else {
        int start = dot + 1;
        MakeCopyInline(result, mText + start);
    }
}

bool EFixedString::CharsEqualNoCase(char a, char b)
{
    if (a == b)
        return true;
    if (a >= 'a' && a <= 'z' && b >= 'A' && b <= 'Z')
        return a - 0x20 == b;
    if (b >= 'a' && b <= 'z' && a >= 'A' && a <= 'Z')
        return b - 0x20 == a;
    return false;
}
