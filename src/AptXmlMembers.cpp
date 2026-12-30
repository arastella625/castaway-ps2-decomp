// The members of XMLNode (codes 1 to 16) and XML (100 to 112), found with one perfect hash.
#include "AptMembersIndex.h"
#include "common/StringFunctions.h"

inline unsigned int XmlMemberIndex::hash(const char *text, unsigned int length)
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
        break;
    }
    return hash;
}

const AptMemberName *XmlMemberIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 15 && length >= 4) {
        int key = hash(text, length);
        if (key <= 76 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}
