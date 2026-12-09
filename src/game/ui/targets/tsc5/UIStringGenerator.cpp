#include "game/ui/targets/tsc5/UIStringGenerator.h"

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
