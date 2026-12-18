#ifndef BASE_CORE_EFIXEDSTRING_H
#define BASE_CORE_EFIXEDSTRING_H

#include "common/StringFunctions.h"
#include "common/types.h"

// Wii: EFixedString, a string in a buffer of fixed size that somebody else owns. Text that
// doesn't fit is cut off.
class EFixedString {
public:
    char *mText; // 0x0
    int mSize;   // 0x4  of the buffer, terminator included

    EFixedString() {}
    ~EFixedString();

    void Init(void *buffer, int size, bool unused);
    EFixedString &MakeCopy(const char *text);
    EFixedString &MakeUpper(); // our name
    int FindNoCase(const char *text) const;
    void Remove(EFixedString &result, char c);
    // What follows the last dot, or nothing when a backslash comes after it.
    void ExtractExtension(EFixedString &result) const;

    static bool CharsEqualNoCase(char a, char b);

    // Inlined on PS2. The last one is -1 when the character isn't there.
    int FindLast(char c) const
    {
        int i = strlen(mText) - 1;
        for (const char *p = mText + i; i >= 0; i--, p--) {
            if (*p == c)
                return i;
        }
        return -1;
    }
    int Find(char c) const
    {
        int i = 0;
        for (const char *p = mText; *p; p++) {
            if (*p == c)
                return i;
            i++;
        }
        return -1;
    }
};

// Wii: TString<260>, an EFixedString with its buffer behind it.
template <int size> class TString : public EFixedString {
public:
    char mBuffer[size]; // 0x8

    TString() { Init(mBuffer, size, true); }
    TString(const char *text)
    {
        Init(mBuffer, size, true);
        MakeCopy(text);
    }
    TString(const TString<size> &other);
    // Wii: ExtractExtension__12TString<260>CFv returns a string. On PS2 the workspace is the
    // caller's temporary, not a local in here: its address is worked out afresh at each use.
    const char *ExtractExtension(const TString<size> &work) const
    {
        EFixedString::ExtractExtension((EFixedString &)work);
        return work.mText;
    }
};

extern const char *_fixedStringNull; // 0x49FCDC, the empty string

#endif
