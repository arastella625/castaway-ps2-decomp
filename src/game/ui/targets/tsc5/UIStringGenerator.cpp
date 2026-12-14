#include "game/ui/targets/tsc5/UIStringGenerator.h"

UIStringGenerator::~UIStringGenerator()
{
    for (int i = 0; i < mCount; i++)
        delete[] mStrings[i];
    delete[] mStrings;
}
