#ifdef NON_MATCHING
// All 49 words of the game's copy of TextFormat::copyTextFormatObj (0x389938) line up; ours has
// one more nop, after the mtc1 of the constant -1.0f.
#define TEXTFORMAT_OUT_OF_LINE
#define EASTRINGC_DEFER_INLINES
#include "AptTextFormat.h"
#undef EASTRINGC_DEFER_INLINES
#endif
#include "AptMembersIndex.h"

inline unsigned int TextFormatMembersIndex::hash(const char *text, unsigned int length)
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
    case 1:
        hash += values.mValue[(unsigned char)text[0]];
        break;
    }
    return hash;
}

const AptMemberName *TextFormatMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 11 && length >= 3) {
        int key = hash(text, length);
        if (key <= 36 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}
