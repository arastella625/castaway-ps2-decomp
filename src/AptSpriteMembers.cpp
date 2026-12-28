#include "AptMembersIndex.h"

inline unsigned int SpriteMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    int hash = length;
    switch (hash) {
    default:
    case 8:
        hash += values.mValue[(unsigned char)text[7]];
    case 7:
    case 6:
        hash += values.mValue[(unsigned char)text[5]];
    case 5:
    case 4:
    case 3:
    case 2:
        hash += values.mValue[(unsigned char)text[1]];
    case 1:
        hash += values.mValue[(unsigned char)text[0]];
        break;
    }
    return hash;
}

const AptMemberName *SpriteMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 20 && length >= 2) {
        int key = hash(text, length);
        if (key <= 211 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}
