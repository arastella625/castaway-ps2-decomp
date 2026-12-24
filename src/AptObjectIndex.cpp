// Part of AptValue.cpp on Wii. Kept apart because the rebuild can't link two jump tables from one
// file here (AptValue::CanCreateScriptObject has the other).
#include "AptMembersIndex.h"

inline unsigned int ObjectIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    int hash = length;
    switch (hash) {
    default:
    case 7:
        hash += values.mValue[(unsigned char)text[6]];
    case 6:
    case 5:
        hash += values.mValue[(unsigned char)text[4]];
    case 4:
    case 3:
    case 2:
    case 1:
        hash += values.mValue[(unsigned char)text[0]];
        break;
    }
    return hash;
}

const AptMemberName *ObjectIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 8 && length >= 3) {
        int key = hash(text, length);
        if (key <= 37 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                const char *name = sNames[index].mName;
                if (*text == *name && !strcmp(text + 1, name + 1))
                    return &sNames[index];
            } else if (index < -37) {
                // Several names share this hash: sLookup has where they start and how many.
                int offset = -1 - 37 - index;
                const AptMemberName *entry = &sNames[37 + sLookup[offset]];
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
