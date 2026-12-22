#include "AptMembersIndex.h"

inline unsigned int SoundMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *SoundMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 11 && length >= 4) {
        int key = hash(text, length);
        if (key <= 11 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}
