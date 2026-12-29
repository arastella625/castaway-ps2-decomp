#include "game/ECheatDMI.h"
#include "common/StringFunctions.h"

// The game calls strcpy here, where the compiler would copy the words itself.
extern "C" char *CallStrcpy(char *to, const char *from) __asm__("strcpy");

// Apart from ECheatDMI.cpp because the rebuild places one jump table per file.
void ECheatDMI::GetValue(char *out)
{
    switch (mCheat->mType) {
    case kCheatBool:
        if (*(bool *)mCheat->mValue)
            CallStrcpy(out, "true");
        else
            CallStrcpy(out, "false");
        break;
    case kCheatByte:
        Sprintf(out, "%d", *(u8 *)mCheat->mValue);
        break;
    case kCheatSignedByte:
    case kCheatSignedByte2:
        Sprintf(out, "%d", *(s8 *)mCheat->mValue);
        break;
    case kCheatShort:
        Sprintf(out, "%d", *(s16 *)mCheat->mValue);
        break;
    case kCheatFloat:
        ((int (*)(char *, const char *, f32))Sprintf)(out, "%f", *(f32 *)mCheat->mValue);
        break;
    default:
        *out = 0;
        break;
    }
}
