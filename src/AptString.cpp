// The string value's inline functions come before EAStringC's inline bodies and after AptValue's.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptArray.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptNativeFunction.h"

#define APTSTRING_CPP APT_SOURCE_DIR "AptString.cpp"

extern "C" int sprintf(char *text, const char *format, ...);

AptString::AptString() : AptValueNoGC((AptVirtualFunctionTable_Indices)1)
{
    mNextFree = 0;
}

AptString::~AptString()
{
}

AptString::AptString(const char *text) : AptValueNoGC((AptVirtualFunctionTable_Indices)1), mString(text)
{
    mNextFree = 0;
}

void AptString::DeleteThis()
{
    Destroy();
}

void AptString::ForceDelete()
{
    Destroy();
}

AptValue *AptString::sMethod_charAt(AptValue *self, int count)
{
    int index = gAptActionInterpreter.stackAt(0)->toInteger();
    EAStringC *string = self->c_string()->GetInternalString();
    if (index < 0)
        return gpUndefinedValue;
    const char *text = string->UTF8_GetBuffer(index);
    if (!text)
        return gpUndefinedValue;
    EAStringC character;
    character.UTF8_Append(text, 1);
    AptString *result = Create();
    result->cpy(&character);
    return result;
}

#ifdef NON_MATCHING
// 28 of 133 words, all register choice in the inlined decoder: the game keeps the lead byte's
// bits in v0 and the second byte in v1, ours swaps them. The game's own copy of
// UTF8_ReadCharacter (0x3B5298) has the same choice. One expression per branch is further off
// (102 of 134) although EAString.cpp's functions match with it.
// Tried: c <<= 6 as its own step (23 words), byte locals, text++, a separate next pointer,
// lead as int, the operands swapped.
// Inline on Wii too. The same decoder as UTF8_ReadCharacter, without the step to the next one.
inline int EAStringC::UTF8_GetCharacter(const char *text)
{
    unsigned char lead = *text;
    int c;
    if (lead < 0x80) {
        c = lead;
    } else if ((lead & 0xE0) == 0xC0) {
        c = (lead & 0x1F) << 6;
        c |= text[1] & 0x3F;
    } else if ((lead & 0xF0) == 0xE0) {
        c = (lead & 0xF) << 12;
        c |= (text[1] & 0x3F) << 6;
        c |= text[2] & 0x3F;
    } else {
        c = (lead & 0x7) << 18;
        c |= (text[1] & 0x3F) << 12;
        c |= (text[2] & 0x3F) << 6;
        c |= text[3] & 0x3F;
    }
    return c;
}

// EAString.cpp has this body too; it can't go in the header, where that file's own calls to
// it would be inlined.
inline const char *EAStringC::UTF8_ReadCharacter(const char *text, int *character)
{
    unsigned char lead = *text;
    int c;
    if (lead < 0x80) {
        c = lead;
        text += 1;
    } else if ((lead & 0xE0) == 0xC0) {
        c = (lead & 0x1F) << 6;
        c |= text[1] & 0x3F;
        text += 2;
    } else if ((lead & 0xF0) == 0xE0) {
        c = (lead & 0xF) << 12;
        c |= (text[1] & 0x3F) << 6;
        c |= text[2] & 0x3F;
        text += 3;
    } else {
        c = (lead & 0x7) << 18;
        c |= (text[1] & 0x3F) << 12;
        c |= (text[2] & 0x3F) << 6;
        c |= text[3] & 0x3F;
        text += 4;
    }
    *character = c;
    return text;
}

// BUG: returns the code as a string, where Flash returns a number.
AptValue *AptString::sMethod_charCodeAt(AptValue *self, int count)
{
    int index = gAptActionInterpreter.stackAt(0)->toInteger();
    EAStringC *string = self->c_string()->GetInternalString();
    if (index < 0)
        return gpUndefinedValue;
    const char *text = string->UTF8_GetBuffer(index);
    if (!text)
        return gpUndefinedValue;
    int character = EAStringC::UTF8_GetCharacter(text);
    char buffer[12];
    sprintf(buffer, "%d", character);
    EAStringC code(buffer);
    AptString *result = Create();
    result->cpy(&code);
    return result;
}
#endif

AptValue *AptString::sMethod_concat(AptValue *self, int count)
{
    EAStringC text;
    self->toString(text);
    for (int i = 0; i < count; i++) {
        EAStringC argument;
        gAptActionInterpreter.stackAt(i)->toString(argument);
        text += argument;
    }
    AptString *result = Create();
    result->mString = text;
    return result;
}

AptValue *AptString::sMethod_fromCharCode(AptValue *self, int count)
{
    EAStringC text((unsigned int)(count * 2));
    for (int i = 0; i < count; i++) {
        int code = gAptActionInterpreter.stackAt(i)->toInteger();
        EAStringC character;
        character.UTF8_Initialize(code);
        text += character;
    }
    AptString *result = Create();
    result->cpy(&text);
    return result;
}

AptValue *AptString::sMethod_indexOf(AptValue *self, int count)
{
    EAStringC text;
    EAStringC wanted;
    int start = 0;
    self->toString(text);
    if (count == 0)
        return gpUndefinedValue;
    gAptActionInterpreter.stackAt(0)->toString(wanted);
    if (count == 2) {
        start = gAptActionInterpreter.stackAt(1)->toInteger();
        if (start < 0)
            start = 0;
    }
    return AptInteger::Create(text.UTF8_Find(wanted.c_str(), start));
}

AptValue *AptString::sMethod_lastIndexOf(AptValue *self, int count)
{
    return gpUndefinedValue;
}

AptValue *AptString::sMethod_slice(AptValue *self, int count)
{
    EAStringC text;
    int start = -1;
    int end = 9999999;
    if (count == 0)
        return gpUndefinedValue;
    if (count >= 1)
        start = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count >= 2)
        end = gAptActionInterpreter.stackAt(1)->toInteger();
    self->toString(text);
    int size = text.UTF8_Size();
    if (start < 0)
        start += size;
    if (end < 0)
        end += size;
    if (start < 0)
        start = 0;
    if (end < 0)
        end = 0;
    if (start >= size)
        start = size;
    if (end >= size)
        end = size;
    EAStringC part;
    part = text.UTF8_Mid(start, end - start);
    AptString *result = Create();
    result->mString = part;
    return result;
}

#ifdef NON_MATCHING
// 28 of 402 words, the same register choice in the decoder (see sMethod_charCodeAt).
AptValue *AptString::sMethod_split(AptValue *self, int count)
{
    AptArray *result = new AptArray;
    if (count == 0) {
        result->set(0, self);
    } else if (count >= 1) {
        EAStringC separator;
        int limit = 999999;
        gAptActionInterpreter.stackAt(0)->toString(separator);
        if (count >= 2)
            limit = gAptActionInterpreter.stackAt(1)->toInteger();
        EAStringC text(*self->c_string()->GetInternalString());
        int separatorSize = separator.Size();
        if (separatorSize == 0) {
            const char *p = text.c_str();
            for (int i = 0; i < limit; i++) {
                int c;
                p = EAStringC::UTF8_ReadCharacter(p, &c);
                if (c == 0)
                    break;
                EAStringC character;
                character.UTF8_Initialize(c);
                AptString *part = Create();
                part->cpy(character.c_str());
                result->set(i, part);
            }
        } else {
            int start = 0;
            int i = 0;
            const char *p = text.c_str();
            while (i < limit) {
                int end = text.Find(separator.c_str(), start);
                if (end == -1) {
                    AptString *part = Create();
                    EAStringC rest;
                    if (start != end)
                        rest.Append(text.c_str() + start, end - start);
                    part->cpy(&rest);
                    result->set(i, part);
                    break;
                }
                AptString *part = Create();
                EAStringC piece;
                piece.Append(p + start, end - start);
                part->cpy(&piece);
                result->set(i, part);
                start = end + separatorSize;
                i++;
            }
        }
    }
    return result;
}
#endif

AptValue *AptString::sMethod_substr(AptValue *self, int count)
{
    EAStringC text;
    int start = -1;
    int length = 9999999;
    if (count == 0)
        return gpUndefinedValue;
    if (count >= 1)
        start = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count >= 2)
        length = gAptActionInterpreter.stackAt(1)->toInteger();
    self->toString(text);
    int size = text.UTF8_Size();
    if (start < 0)
        start += size;
    AptString *result = Create();
    result->mString = text.UTF8_Mid(start, length);
    return result;
}

AptValue *AptString::sMethod_substring(AptValue *self, int count)
{
    EAStringC text;
    int start = -1;
    int end = 9999999;
    if (count == 0)
        return gpUndefinedValue;
    if (count >= 1)
        start = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count >= 2)
        end = gAptActionInterpreter.stackAt(1)->toInteger();
    if (start > end) {
        int swap = end;
        end = start;
        start = swap;
    }
    if (start < 0)
        start = 0;
    if (end < 0)
        end = 0;
    if (start > end) {
        int swap = end;
        end = start;
        start = swap;
    }
    self->toString(text);
    AptString *result = Create();
    result->mString = text.UTF8_Mid(start, end - start);
    return result;
}

AptValue *AptString::sMethod_toLowerCase(AptValue *self, int count)
{
    EAStringC text;
    self->toString(text);
    text.UTF8_MakeLower();
    AptString *result = Create();
    result->mString = text;
    return result;
}

AptValue *AptString::sMethod_toUpperCase(AptValue *self, int count)
{
    EAStringC text;
    self->toString(text);
    text.UTF8_MakeUpper();
    AptString *result = Create();
    result->mString = text;
    return result;
}

AptString *AptString::Create(const char *text)
{
    AptString *string = StringPool::spFirstFree;
    if (string) {
        StringPool::spFirstFree = string->mNextFree;
        string->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(string);
        if (!string->mString.IsEmpty())
            string->mString.ReserveSize(0);
        string->cpy(text);
        return string;
    }
    return new AptString(text);
}

inline unsigned int StringMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *StringMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 12 && length >= 5) {
        int key = hash(text, length);
        if (key <= 22 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                const char *name = sNames[index].mName;
                if (*text == *name && !strcmp(text + 1, name + 1))
                    return &sNames[index];
            } else if (index < -13) {
                // Several names share this hash: sLookup has where they start and how many.
                int offset = -1 - 13 - index;
                const AptMemberName *entry = &sNames[13 + sLookup[offset]];
                const AptMemberName *end = entry + -sLookup[offset + 1];
                while (entry < end) {
                    const char *name = entry->mName;
                    if (*text == *name && !strcmp(text + 1, name + 1))
                        return entry;
                    entry++;
                }
            }
        }
    }
    return 0;
}

void AptString::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(charAt, APTSTRING_CPP, 0x9b)
    APT_RELEASE_NATIVE_METHOD(charCodeAt, APTSTRING_CPP, 0x9c)
    APT_RELEASE_NATIVE_METHOD(concat, APTSTRING_CPP, 0x9d)
    APT_RELEASE_NATIVE_METHOD(fromCharCode, APTSTRING_CPP, 0x9e)
    APT_RELEASE_NATIVE_METHOD(indexOf, APTSTRING_CPP, 0x9f)
    APT_RELEASE_NATIVE_METHOD(lastIndexOf, APTSTRING_CPP, 0xa0)
    APT_RELEASE_NATIVE_METHOD(slice, APTSTRING_CPP, 0xa1)
    APT_RELEASE_NATIVE_METHOD(split, APTSTRING_CPP, 0xa2)
    APT_RELEASE_NATIVE_METHOD(substr, APTSTRING_CPP, 0xa3)
    APT_RELEASE_NATIVE_METHOD(substring, APTSTRING_CPP, 0xa4)
    APT_RELEASE_NATIVE_METHOD(toLowerCase, APTSTRING_CPP, 0xa5)
    APT_RELEASE_NATIVE_METHOD(toUpperCase, APTSTRING_CPP, 0xa6)
}

AptValue *AptString::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? StringMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1: { // length
            EAStringC text;
            context->toString(text);
            return AptInteger::Create(text.UTF8_Size());
        }
        case 2:
            APT_NATIVE_METHOD(charAt, APTSTRING_CPP, 0x224)
        case 3:
            APT_NATIVE_METHOD(charCodeAt, APTSTRING_CPP, 0x228)
        case 4:
            APT_NATIVE_METHOD(concat, APTSTRING_CPP, 0x22c)
        case 5:
            APT_NATIVE_METHOD(fromCharCode, APTSTRING_CPP, 0x230)
        case 6:
            APT_NATIVE_METHOD(indexOf, APTSTRING_CPP, 0x234)
        case 7:
            APT_NATIVE_METHOD(lastIndexOf, APTSTRING_CPP, 0x238)
        case 8:
            APT_NATIVE_METHOD(slice, APTSTRING_CPP, 0x23c)
        case 9:
            APT_NATIVE_METHOD(split, APTSTRING_CPP, 0x240)
        case 10:
            APT_NATIVE_METHOD(substr, APTSTRING_CPP, 0x244)
        case 11:
            APT_NATIVE_METHOD(substring, APTSTRING_CPP, 0x248)
        case 12:
            APT_NATIVE_METHOD(toLowerCase, APTSTRING_CPP, 0x24c)
        case 13:
            APT_NATIVE_METHOD(toUpperCase, APTSTRING_CPP, 0x250)
        }
    }
    return 0;
}

// Frees the strings kept for reuse.
void StringPool::ClearTemporaryPool()
{
    while (spFirstFree) {
        AptString *next = spFirstFree->mNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = next;
    }
}
