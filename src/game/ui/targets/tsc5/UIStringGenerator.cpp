#include "game/ui/targets/tsc5/UIStringGenerator.h"
#include "common/StringFunctions.h"

// Copied by strcpy and strcat: calls only when the compiler cannot see the strings.
static const char sZeroPad[] = "%0";
static const char sDecimal[] = "d";

// Wii: UIStringGenerator's helper, inlined on PS2. The number with its leading zeros.
static inline void FillNumberField(char *text, int number, int digits)
{
    char format[16];
    strcpy(format, sZeroPad);
    Sprintf(format + 2, "%d", digits);
    strcat(format, sDecimal);
    Sprintf(text, format, number);
}

UIStringGenerator::UIStringGenerator(const char *format, int count, int digits)
{
    mCount = count;
    mStrings = new u16 *[mCount];
    int size = strlen(format) + digits + 1;
    for (int i = 0; i < mCount; i++) {
        char number[32];
        mStrings[i] = (u16 *)new char[size];
        FillNumberField(number, i, digits);
        Sprintf((char *)mStrings[i], format, number);
    }
}

const char *UIStringGenerator::GetString(int i) const
{
    if (i >= 0 && i < mCount)
        return (const char *)mStrings[i];
    return 0;
}

UIStringGenerator::~UIStringGenerator()
{
    for (int i = 0; i < mCount; i++)
        delete[] mStrings[i];
    delete[] mStrings;
}
