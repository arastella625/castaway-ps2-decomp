#include "base/core/TArray.h"
#include "common/EString.h"

template <> void TArray<EString, TArrayDefaultAllocator>::Add(EString const &item); // 0x3E04D8

static inline bool IsIn(char c, const char *characters)
{
    bool found = false;
    for (; *characters; characters++) {
        if (c == *characters)
            found = true;
    }
    return found;
}

inline bool EString::GetNextTokenInString(const char *separators, u32 &start, u32 &end) const
{
    if ((int)start < GetLength()) {
        const char *to = data + start;
        while (IsIn(*to, separators))
            to++;
        const char *from = to;
        while (*to && !IsIn(*to, separators))
            to++;
        if (from == to) {
            end = start;
            return false;
        }
        start = from - data;
        end = to - data;
        return true;
    }
    return false;
}

int EString::Tokenize(const char *separators, TArray<EString, TArrayDefaultAllocator> &tokens) const
{
    if (!*data)
        return 0;
    u32 start = 0;
    u32 end = 0;
    while (GetNextTokenInString(separators, start, end)) {
        tokens.Add(Mid(start, end - start));
        start = end + 1;
    }
    return tokens.mCount;
}
