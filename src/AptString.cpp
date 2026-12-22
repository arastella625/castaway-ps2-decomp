#include "AptMembersIndex.h"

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
