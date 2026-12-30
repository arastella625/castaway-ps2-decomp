#include "game/ECheatDMI.h"

// Apart from ECheatDMI.cpp because the rebuild places one jump table per file.
// The same by one to ten steps, as far as the stick is pushed, stopping at the type's ends.
void ECheatDMI::ButtonPress(EDebugMenuButton button, f32 amount)
{
    int step = (int)(amount * 10.0f);
    step = step > 0 ? (step > 10 ? 10 : step) : 1;
    switch (mCheat->mType) {
    case kCheatBool:
    case kCheatFloat:
        break;
    case kCheatByte: {
        u8 *field = (u8 *)mCheat->mValue;
        int value = *field;
        if (button == 0)
            value -= step;
        else
            value += step;
        value = value < 0 ? 0 : (value > 0xff ? 0xff : value);
        *field = value;
        break;
    }
    case kCheatSignedByte: {
        s8 *field = (s8 *)mCheat->mValue;
        int value = *field;
        if (button == 0)
            value -= step;
        else
            value += step;
        value = value < -0x80 ? -0x80 : (value > 0x7f ? 0x7f : value);
        *field = value;
        break;
    }
    case kCheatShort: {
        s16 *field = (s16 *)mCheat->mValue;
        int value = *field;
        if (button == 0)
            value -= step;
        else
            value += step;
        value = value < -0x8000 ? -0x8000 : (value > 0x7fff ? 0x7fff : value);
        *field = value;
        break;
    }
    }
}
