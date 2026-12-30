#include "AptMembersIndex.h"

inline unsigned int StageMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    int hash = length;
    switch (hash) {
    default:
    case 8:
        hash += values.mValue[(unsigned char)text[7]];
    case 7:
    case 6:
    case 5:
    case 4:
        hash += values.mValue[(unsigned char)text[3]];
    case 3:
    case 2:
        hash += values.mValue[(unsigned char)text[1]];
        break;
    }
    return hash;
}

const AptMemberName *StageMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 14 && length >= 5) {
        int key = hash(text, length);
        if (key <= 14 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                if (length == sLengths[index]) {
                    const char *name = sNames[index].mName;
                    if (*text == *name && !memcmp(text + 1, name + 1, length - 1))
                        return &sNames[index];
                }
            }
        }
    }
    return 0;
}
