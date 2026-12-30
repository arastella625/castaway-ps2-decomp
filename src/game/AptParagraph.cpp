#include "game/AptParagraph.h"
#include "game/AptLine.h"

void AptParagraph::Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add)
{
    if (mLines) {
        AptLine *line = mLines;
        while (line) {
            AptLine *next = line->mNext;
            line->Draw(rc, matrix, multiply, add);
            line = next;
        }
    }
}

void AptParagraph::Clear()
{
    mCount = 0;
    if (mLines) {
        AptLine *line = mLines;
        while (line) {
            AptLine *next = line->mNext;
            delete line;
            line = next;
        }
        mLines = 0;
    }
}

int AptParagraph::GetWideHexValue(const u16 *text, int start, int count) const
{
    u16 digits[16];
    ewcslen(text);
    int value = 0;
    ewcsncpy(digits, text + start, count);
    digits[count] = 0;
    int place = 1;
    for (int i = count - 1; i >= 0; i--) {
        if (digits[i] >= '0' && digits[i] <= '9')
            value += (digits[i] - '0') * place;
        else if (digits[i] >= 'A' && digits[i] <= 'F')
            value += (digits[i] - 'A' + 10) * place;
        else if (digits[i] >= 'a' && digits[i] <= 'f')
            value += (digits[i] - 'a' + 10) * place;
        place *= 16;
    }
    return value;
}
