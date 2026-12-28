// Wii: EAString.cpp, Apt's string class (EAStringC.h) outside the members the game inlines.
// The PS2 copy inlines every small accessor the Wii calls (GetLength, AllocateBuffer,
// SetInternalSize and the rest), so most bodies here are the Wii's with those calls spelled out.
#include "EAStringC.h"

extern "C" void *memcpy(void *to, const void *from, unsigned int size);
extern "C" void *memset(void *to, int value, unsigned int size);
extern "C" void *memmove(void *to, const void *from, unsigned int size);
extern "C" char *strstr(const char *text, const char *find);
extern "C" char *strchr(const char *text, int c);
extern "C" char *strlwr(char *text);
// The C library's, 0x47D010; its list is a plain pointer to the arguments.
extern "C" int vsnprintf(char *buffer, unsigned int size, const char *format, char *args);

EAStringC::EAStringC(unsigned int size)
{
    if (size) {
        AllocateBuffer(size);
        SetInternalSize(0);
        InvalidateHashValue();
        GetInternalBuffer()[0] = 0;
    } else {
        mData = &s_EmptyInternalData;
        s_EmptyInternalData.mRefCount++;
    }
}

EAStringC::EAStringC(unsigned int fill, unsigned int size)
{
    if (size) {
        AllocateBuffer(size);
        memset(GetInternalBuffer(), fill, size);
        SetInternalSize(size);
        InvalidateHashValue();
        GetInternalBuffer()[size] = 0;
    } else {
        mData = &s_EmptyInternalData;
        s_EmptyInternalData.mRefCount++;
    }
}

EAStringC &EAStringC::operator+=(const EAStringC &other)
{
    unsigned int length = GetLength();
    if (length == 0) {
        *this = other;
        return *this;
    }
    unsigned int otherLength = other.GetLength();
    if (otherLength == 0)
        return *this;
    ChangeBuffer(length + otherLength, 0, length, kCBNoPushZero, length + otherLength);
    memcpy(GetInternalBuffer() + length, other.GetBuffer(), otherLength + 1);
    return *this;
}

EAStringC &EAStringC::operator+=(const char *text)
{
    unsigned int length = GetLength();
    if (length == 0) {
        *this = EAStringC(text);
        return *this;
    }
    unsigned int textLength = strlen(text);
    if (textLength == 0)
        return *this;
    ChangeBuffer(length + textLength, 0, length, kCBNoPushZero, length + textLength);
    memcpy(GetInternalBuffer() + length, text, textLength + 1);
    return *this;
}

EAStringC operator+(const char *text, const EAStringC &string)
{
    unsigned int stringLength = string.GetLength();
    if (stringLength == 0)
        return EAStringC(text);
    unsigned int textLength = strlen(text);
    if (textLength == 0)
        return string;
    unsigned int length = textLength + stringLength;
    EAStringC result(length);
    char *buffer = result.GetInternalBuffer();
    memcpy(buffer, text, textLength);
    memcpy(buffer + textLength, string.GetBuffer(), stringLength);
    buffer[length] = 0;
    result.SetInternalSize(length);
    result.InvalidateHashValue();
    return result;
}

EAStringC &EAStringC::Duplicate(const EAStringC &other)
{
    unsigned int length = other.GetLength();
    ReserveSize(length);
    char *buffer = GetInternalBuffer();
    memcpy(buffer, other.GetBuffer(), length);
    buffer[length] = 0;
    SetInternalSize(length);
    mData->mHash = other.mData->mHash;
    return *this;
}

void EAStringC::ReserveSize(unsigned int size)
{
    unsigned int length = GetLength();
    if (length > size)
        length = size;
    ChangeBuffer(size, 0, length, kCBPushZero, length);
}

bool EAStringC::IsEnoughSize(unsigned int size) const
{
    return size < GetInternalMaxSize();
}

EAStringC &EAStringC::Append(const char *text, unsigned int count)
{
    unsigned int n = 0;
    const char *p = text;
    while (n < count && *p++)
        n++;
    if (n == 0)
        return *this;
    unsigned int length = GetLength();
    ChangeBuffer(length + n, 0, length, kCBPushZero, length + n);
    memcpy(GetInternalBuffer() + length, text, n);
    return *this;
}

void EAStringC::Format(const char *format, ...)
{
    char *args = (char *)__builtin_next_arg(format) - (8 - __builtin_args_info(2)) * 8;
    vsFormat(format, args);
}

// Starts with four bytes a format character and doubles until vsnprintf fits.
void EAStringC::vsFormat(const char *format, char *args)
{
    unsigned int size = strlen(format) * 4;
    char *buffer;
    int written;
    for (;;) {
        ChangeBuffer(size, 0, 0, kCBNoPushZero, 0);
        buffer = GetInternalBuffer();
        written = vsnprintf(buffer, GetInternalMaxSize(), format, args);
        if (written >= 0)
            break;
        size *= 2;
    }
    buffer[written] = 0;
    SetInternalSize(written);
    InvalidateHashValue();
}

int EAStringC::Find(const char *text, int start) const
{
    if (start >= (int)GetLength())
        return -1;
    const char *found = strstr(GetBuffer() + (start < 0 ? 0 : start), text);
    if (found)
        return found - GetBuffer();
    return -1;
}

int EAStringC::Find(char c, int start) const
{
    if (start >= (int)GetLength())
        return -1;
    const char *found = strchr(GetBuffer() + (start < 0 ? 0 : start), c);
    if (found)
        return found - GetBuffer();
    return -1;
}

int EAStringC::Delete(int start, int count)
{
    int end = start + count;
    if (count <= 0 || end <= 0) {
        Clear();
        return 0;
    }
    if (start < 0)
        start = 0;
    int length = GetLength();
    if (end >= length)
        end = length;
    int newLength;
    if (start == 0) {
        newLength = length - end;
        ChangeBuffer(newLength, end, newLength, kCBPushZero, newLength);
        return newLength;
    }
    if (end == length) {
        ChangeBuffer(start, 0, start, kCBPushZero, start);
        return start;
    }
    char *buffer = GetInternalBuffer();
    int rest = length - end;
    newLength = start + rest;
    ChangeBuffer(newLength, 0, start, kCBNoPushZero, newLength);
    memcpy(GetInternalBuffer() + start, buffer + end, rest + 1);
    return newLength;
}

EAStringC EAStringC::Left(int count) const
{
    if (count <= 0)
        return EAStringC(kEmptyString);
    if ((unsigned int)count >= GetLength())
        return *this;
    EAStringC result(*this);
    result.ChangeBuffer(count, 0, count, kCBPushZero, count);
    return result;
}

EAStringC EAStringC::Mid(int start) const
{
    if (start <= 0)
        return *this;
    int count = GetLength() - start;
    if (count <= 0)
        return EAStringC(kEmptyString);
    EAStringC result(*this);
    result.ChangeBuffer(count, start, count, kCBPushZero, count);
    return result;
}

EAStringC EAStringC::Mid(int start, int count) const
{
    int first = start;
    if (start < 0) {
        count += start;
        first = 0;
    }
    if (count <= 0)
        return EAStringC(kEmptyString);
    int available = GetLength() - first;
    if (available <= 0)
        return EAStringC(kEmptyString);
    if (count < available)
        available = count;
    EAStringC result(*this);
    // BUG: copies from the start as given, which is negative when it was clamped above.
    result.ChangeBuffer(available, start, available, kCBPushZero, available);
    return result;
}

EAStringC &EAStringC::MakeLower()
{
    unsigned int length = GetLength();
    ChangeBuffer(length, 0, length, kCBPushZero, length);
    strlwr(GetInternalBuffer());
    return *this;
}

// Counts the characters from the end that are in chars, then keeps the rest.
EAStringC &EAStringC::TrimRight(const char *chars)
{
    unsigned int length = GetLength();
    const char *p = GetBuffer() + length - 1;
    unsigned int count = 0;
    while (count < length && strchr(chars, *p--))
        count++;
    EAStringC result;
    result = Left(length - count);
    *this = result;
    return *this;
}

// Removes suffix if the string ends with it; returns whether it did.
bool EAStringC::EndWithRemove(const char *suffix)
{
    unsigned int length = GetLength();
    unsigned int suffixLength = strlen(suffix);
    if (length < suffixLength)
        return false;
    if (memcmp(GetBuffer() + length - suffixLength, suffix, suffixLength) != 0)
        return false;
    *this = Left(length - suffixLength);
    return true;
}

// The UTF-8 helpers. The Wii keeps them as functions; the PS2 inlines each into the function
// that uses it, except UTF8_ReadCharacter where a helper above it calls it: that is defined
// further down, so those calls stay calls, and its own copy goes at the end of the file.
inline const char *EAStringC::UTF8_GetBuffer(const char *text, int index)
{
    for (int i = 0; i < index; i++) {
        int c;
        text = UTF8_ReadCharacter(text, &c);
        if (c == 0)
            return 0;
    }
    return text;
}

const char *EAStringC::UTF8_GetBuffer(int index)
{
    return UTF8_GetBuffer(GetBuffer(), index);
}

int EAStringC::UTF8_Size() const
{
    const char *p = GetBuffer();
    int count = 0;
    for (;;) {
        int c;
        p = UTF8_ReadCharacter(p, &c);
        if (c == 0)
            break;
        count++;
    }
    return count;
}

EAStringC EAStringC::UTF8_Mid(int start) const
{
    int index = start;
    if (index < 0)
        index = 0;
    const char *text = GetBuffer();
    const char *p = UTF8_GetBuffer(text, index);
    if (p == 0)
        return EAStringC(kEmptyString);
    return Mid(p - text);
}

EAStringC EAStringC::UTF8_Mid(int start, int count) const
{
    if (start < 0) {
        // BUG: should add the negative start, as Mid does; this lengthens the count.
        count -= start;
        start = 0;
    }
    if (count <= 0)
        return EAStringC(kEmptyString);
    const char *text = GetBuffer();
    const char *first = UTF8_GetBuffer(text, start);
    if (first == 0)
        return EAStringC(kEmptyString);
    const char *last = UTF8_GetBuffer(first, count);
    if (last == 0)
        return Mid(first - text);
    return Mid(first - text, last - first);
}

// Decodes one character of up to four bytes and returns the byte after it.
inline const char *EAStringC::UTF8_ReadCharacter(const char *text, int *character)
{
    unsigned char lead = *text;
    int c;
    if (lead < 0x80) {
        c = lead;
        text += 1;
    } else if ((lead & 0xE0) == 0xC0) {
        c = ((lead & 0x1F) << 6) | (text[1] & 0x3F);
        text += 2;
    } else if ((lead & 0xF0) == 0xE0) {
        c = ((lead & 0xF) << 12) | ((text[1] & 0x3F) << 6) | (text[2] & 0x3F);
        text += 3;
    } else {
        c = ((lead & 0x7) << 18) | ((text[1] & 0x3F) << 12) | ((text[2] & 0x3F) << 6) |
            (text[3] & 0x3F);
        text += 4;
    }
    *character = c;
    return text;
}

// Steps over count characters, or up to and past the terminator.
static inline const char *UTF8_Skip(const char *text, int count)
{
    for (int i = 0; i < count; i++) {
        int c;
        text = EAStringC::UTF8_ReadCharacter(text, &c);
        if (c == 0)
            break;
    }
    return text;
}

#ifdef NON_MATCHING
// 57 of 67 words by the verifier, all register choice: the game keeps text in $a1 through the
// loop and gives the inlined decoder one more temporary ($t0), so its delay slots fill
// differently. The verifier does not count the decoder's own copy (0x3B5298), so its source is
// proven only through the matched functions that use it.
// Tried: the loop inline here, a pointer copy of text, the loop as an inline helper
// (UTF8_Skip), the decoder advancing its own parameter, the lead byte as int.
// Appends at most count characters of text.
EAStringC &EAStringC::UTF8_Append(const char *text, int count)
{
    return Append(text, UTF8_Skip(text, count) - text);
}
#endif

inline int EAStringC::UTF8_GetCharacterSize(const char *text)
{
    unsigned char c = *text;
    if (c < 0x80)
        return 1;
    if ((c & 0xE0) == 0xC0)
        return 2;
    if ((c & 0xF0) == 0xE0)
        return 3;
    return 4;
}

// Counts characters from text until the byte offset reaches end. The four values it takes
// are copied into $a0 to $a3 just before the loop in UTF8_Find, which is how an inlined
// call's arguments look; the Wii has the loop in UTF8_Find itself.
static inline int UTF8_CountTo(int index, const char *text, int position, int end)
{
    while (position < end) {
        int size = EAStringC::UTF8_GetCharacterSize(text);
        position += size;
        text += size;
        index++;
    }
    return index;
}

// Returns the character index of text at or after the character start, or -1.
int EAStringC::UTF8_Find(const char *text, int start) const
{
    const char *buffer = GetBuffer();
    const char *p = UTF8_GetBuffer(buffer, start);
    if (p == 0)
        return -1;
    int position = p - buffer;
    int found = Find(text, position);
    if (found < 0)
        return -1;
    // BUG: counts from the start of the string rather than from position.
    return UTF8_CountTo(start, buffer, position, found);
}

// newlib's ctype macros, as the game has them (_U is 1, _L is 2).
extern "C" const char _ctype_[];
#define CTYPE_TOLOWER(c) (((_ctype_ + 1)[(int)(c)] & 1) ? (c) + 32 : (c))
#define CTYPE_TOUPPER(c) (((_ctype_ + 1)[(int)(c)] & 2) ? (c) - 32 : (c))

inline void EAStringC::UTF8_SetCharacter(char *text, int c)
{
    if (c < 0x80) {
        text[0] = c;
    } else if (c < 0x800) {
        text[0] = (c >> 6) | 0xC0;
        text[1] = (c & 0x3F) | 0x80;
    } else if (c < 0x10000) {
        text[0] = (c >> 12) | 0xE0;
        text[1] = ((c >> 6) & 0x3F) | 0x80;
        text[2] = (c & 0x3F) | 0x80;
    } else {
        text[0] = (c >> 18) | 0xF0;
        text[1] = ((c >> 12) & 0x3F) | 0x80;
        text[2] = ((c >> 6) & 0x3F) | 0x80;
        text[3] = (c & 0x3F) | 0x80;
    }
}

#ifdef NON_MATCHING
// Both 97 of 121 words differ. The game hoists all four lead-byte constants of the inlined
// UTF8_SetCharacter out of the loop (as chars: -0x40, -0x20, -0x10, -0x80); this build hoists
// two and uses ori for 0xE0 and 0xF0, and every register after that moves. Tried: the
// 0xFFFF test as <= and reversed, char casts on each byte.
// Only for characters whose two cases are the same length, as ASCII's are.
EAStringC &EAStringC::UTF8_MakeLower()
{
    unsigned int length = GetLength();
    ChangeBuffer(length, 0, length, kCBPushZero, length);
    char *p = GetInternalBuffer();
    for (;;) {
        char *at = p;
        int c;
        p = (char *)UTF8_ReadCharacter(p, &c);
        if (c == 0)
            break;
        UTF8_SetCharacter(at, CTYPE_TOLOWER(c));
    }
    return *this;
}

EAStringC &EAStringC::UTF8_MakeUpper()
{
    unsigned int length = GetLength();
    ChangeBuffer(length, 0, length, kCBPushZero, length);
    char *p = GetInternalBuffer();
    for (;;) {
        char *at = p;
        int c;
        p = (char *)UTF8_ReadCharacter(p, &c);
        if (c == 0)
            break;
        UTF8_SetCharacter(at, CTYPE_TOUPPER(c));
    }
    return *this;
}
#endif

inline int EAStringC::UTF8_GetCharacterSize(int c)
{
    if (c < 0x80)
        return 1;
    if (c < 0x800)
        return 2;
    if (c < 0x10000)
        return 3;
    return 4;
}

inline void EAStringC::UTF8_SetOneCharacter(int c)
{
    char *text = GetInternalBuffer();
    if (c < 0x80) {
        text[0] = c;
        text[1] = 0;
        SetInternalSize(1);
    } else if (c < 0x800) {
        text[0] = (c >> 6) | 0xC0;
        text[1] = (c & 0x3F) | 0x80;
        text[2] = 0;
        SetInternalSize(2);
    } else if (c < 0x10000) {
        text[0] = (c >> 12) | 0xE0;
        text[1] = ((c >> 6) & 0x3F) | 0x80;
        text[2] = (c & 0x3F) | 0x80;
        text[3] = 0;
        SetInternalSize(3);
    } else {
        text[0] = (c >> 18) | 0xF0;
        text[1] = ((c >> 12) & 0x3F) | 0x80;
        text[2] = ((c >> 6) & 0x3F) | 0x80;
        text[3] = (c & 0x3F) | 0x80;
        text[4] = 0;
        SetInternalSize(4);
    }
    InvalidateHashValue();
}

// The string of the one character c.
EAStringC &EAStringC::UTF8_Initialize(int c)
{
    Clear();
    ReserveSize(UTF8_GetCharacterSize(c));
    UTF8_SetOneCharacter(c);
    return *this;
}

void EAStringC::ChangeBuffer(unsigned int newSize, unsigned int offset, unsigned int copySize,
                             CBPushZero pushZero, unsigned int finalSize)
{
    if (mData->mRefCount == 1 && newSize <= GetInternalMaxSize()) {
        if (offset)
            memmove(GetInternalBuffer(), GetInternalBuffer() + offset, copySize);
        SetInternalSize(finalSize);
        InvalidateHashValue();
        if (pushZero)
            GetInternalBuffer()[finalSize] = 0;
        return;
    }
    StringData *old = mData;
    char *oldBuffer = old->mText;
    if (newSize) {
        AllocateBuffer(newSize + (newSize >> 3));
        SetInternalSize(finalSize);
        InvalidateHashValue();
        memcpy(GetInternalBuffer(), oldBuffer + offset, copySize);
        if (pushZero)
            GetInternalBuffer()[finalSize] = 0;
    } else {
        mData = &s_EmptyInternalData;
        s_EmptyInternalData.mRefCount++;
    }
    DecreaseInternalRefCount(old);
}

void EAStringC::InitFromBuffer(const char *text)
{
    if (*text == 0) {
        mData = &s_EmptyInternalData;
        s_EmptyInternalData.mRefCount++;
        return;
    }
    unsigned int length = strlen(text);
    AllocateBuffer(length);
    SetInternalSize(length);
    InvalidateHashValue();
    memcpy(GetInternalBuffer(), text, length + 1);
}

#ifdef NON_MATCHING
// 4 of 25 words: the game picks 0x4567 with a branch (beqz, then move), this build with movn.
// Tried: ?:, if/return, if/assign, the mask as int, u16 and unsigned int.
// FNV-1a of the text with ASCII capitals folded to lower case; 0 is kept for "not computed",
// so a hash of 0 becomes 0x4567.
inline int EAStringC::CalculateHashValue(const char *text)
{
    unsigned int hash = 0x811C9DC5;
    int c;
    while ((c = *text++) != 0) {
        if (c >= 'A' && c <= 'Z')
            c += 32;
        hash ^= c;
        hash *= 0x1000193;
    }
    u16 result = hash;
    if (result == 0)
        return 0x4567;
    return result;
}

void EAStringC::CalculateHashValue() const
{
    mData->mHash = CalculateHashValue(GetInternalBuffer());
}
#endif
