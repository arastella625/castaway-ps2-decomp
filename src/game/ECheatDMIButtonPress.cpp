#include "game/ECheatDMI.h"

// Apart from ECheatDMI.cpp because the rebuild places one jump table per file.
// Button 0 lowers the value and 1 raises it, wrapping round at the type's ends.
void ECheatDMI::ButtonPress(EDebugMenuButton button)
{
    switch (mCheat->mType) {
    case kCheatBool:
        if (button == 0 || button == 1) {
            bool *value = (bool *)mCheat->mValue;
            *value = !*value;
        }
        break;
    case kCheatByte:
        if (button == 0) {
            u8 *value = (u8 *)mCheat->mValue;
            if (*value > 0)
                *value = *value - 1;
            else
                *value = 0xff;
        } else if (button == 1) {
            u8 *value = (u8 *)mCheat->mValue;
            if (*value < 0xff)
                *value = *value + 1;
            else
                *value = 0;
        }
        break;
    case kCheatFloat:
        if (button == 0)
            *(f32 *)mCheat->mValue -= 0.1f;
        else if (button == 1)
            *(f32 *)mCheat->mValue += 0.1f;
        break;
    case kCheatSignedByte:
        if (button == 0) {
            s8 *value = (s8 *)mCheat->mValue;
            if (*value > -0x80)
                *value = *value - 1;
            else
                *value = 0x7f;
        } else if (button == 1) {
            s8 *value = (s8 *)mCheat->mValue;
            if (*value < 0x7f)
                *value = *value + 1;
            else
                *value = -0x80;
        }
        break;
    case kCheatShort:
        if (button == 0) {
            s16 *value = (s16 *)mCheat->mValue;
            if (*value > -0x8000)
                *value = *value - 1;
            else
                *value = 0x7fff;
        } else if (button == 1) {
            s16 *value = (s16 *)mCheat->mValue;
            if (*value < 0x7fff)
                *value = *value + 1;
            else
                *value = -0x8000;
        }
        break;
    }
}
