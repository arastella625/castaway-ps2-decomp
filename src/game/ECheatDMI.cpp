#include "game/ECheatDMI.h"
#include "common/StringFunctions.h"

void ECheatDMI::GetDescription(char *out, int size)
{
    strncpy(out, mLookup->GetName(), size);
    out[size - 1] = 0;
}

int ECheatDMI::GetType()
{
    return mLookup->GetType();
}

void *ECheatDMI::GetVariable()
{
    return mLookup->GetVarPointer();
}

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sTrue[] = "true";
static const char sFalse[] = "false";

void ECheatDMI::GetValue(char *out)
{
    switch (mLookup->GetType()) {
    case ECheatLookup::TYPE_BOOL:
        if (*(bool *)mLookup->GetVarPointer())
            strcpy(out, sTrue);
        else
            strcpy(out, sFalse);
        break;
    case ECheatLookup::TYPE_U8:
        Sprintf(out, "%d", *(u8 *)mLookup->GetVarPointer());
        break;
    case ECheatLookup::TYPE_S8:
    case ECheatLookup::TYPE_S8_2:
        Sprintf(out, "%d", *(s8 *)mLookup->GetVarPointer());
        break;
    case ECheatLookup::TYPE_S16:
        Sprintf(out, "%d", *(s16 *)mLookup->GetVarPointer());
        break;
    case ECheatLookup::TYPE_FLOAT:
        SPRINTF_FLOAT(out, "%f", *(f32 *)mLookup->GetVarPointer());
        break;
    default:
        *out = 0;
        break;
    }
}

// Button 0 lowers the value and button 1 raises it. A whole number wraps round at its limits.
void ECheatDMI::ButtonPress(EDebugMenuButton button)
{
    switch (mLookup->GetType()) {
    case ECheatLookup::TYPE_BOOL:
        if (button == 0 || button == 1)
            *(bool *)mLookup->GetVarPointer() = !*(bool *)mLookup->GetVarPointer();
        break;
    case ECheatLookup::TYPE_U8:
        if (button == 0) {
            if (*(u8 *)mLookup->GetVarPointer() > 0)
                (*(u8 *)mLookup->GetVarPointer())--;
            else
                *(u8 *)mLookup->GetVarPointer() = 0xFF;
        } else if (button == 1) {
            if (*(u8 *)mLookup->GetVarPointer() < 0xFF)
                (*(u8 *)mLookup->GetVarPointer())++;
            else
                *(u8 *)mLookup->GetVarPointer() = 0;
        }
        break;
    case ECheatLookup::TYPE_FLOAT:
        if (button == 0)
            *(f32 *)mLookup->GetVarPointer() -= 0.1f;
        else if (button == 1)
            *(f32 *)mLookup->GetVarPointer() += 0.1f;
        break;
    case ECheatLookup::TYPE_S8:
        if (button == 0) {
            if (*(s8 *)mLookup->GetVarPointer() > -128)
                (*(s8 *)mLookup->GetVarPointer())--;
            else
                *(s8 *)mLookup->GetVarPointer() = 127;
        } else if (button == 1) {
            if (*(s8 *)mLookup->GetVarPointer() < 127)
                (*(s8 *)mLookup->GetVarPointer())++;
            else
                *(s8 *)mLookup->GetVarPointer() = -128;
        }
        break;
    case ECheatLookup::TYPE_S16:
        if (button == 0) {
            if (*(s16 *)mLookup->GetVarPointer() > -32768)
                (*(s16 *)mLookup->GetVarPointer())--;
            else
                *(s16 *)mLookup->GetVarPointer() = 32767;
        } else if (button == 1) {
            if (*(s16 *)mLookup->GetVarPointer() < 32767)
                (*(s16 *)mLookup->GetVarPointer())++;
            else
                *(s16 *)mLookup->GetVarPointer() = -32768;
        }
        break;
    }
}

// The same for a held button: 1 to 10 at a time, stopping at the limits.
// Not matched: 19 of 71 words. The game loads the high limit into the result and moves the value
// over it when that is lower; this build does it the other way round, with the value in other
// registers. Tried: the CLAMP macro straight into the variable and through a local, an inline
// function (by value and by reference), nested and chained ifs, the high limit written first, and
// step negated inside the sum as on the Wii.
#ifdef NON_MATCHING
#define CLAMP(value, low, high) \
    ((value) < (low) ? (low) : (value) > (high) ? (high) : (value))

void ECheatDMI::ButtonPress(EDebugMenuButton button, f32 amount)
{
    int step = CLAMP((int)(amount * 10.0f), 1, 10);
    switch (mLookup->GetType()) {
    case ECheatLookup::TYPE_BOOL:
    case ECheatLookup::TYPE_FLOAT:
        break;
    case ECheatLookup::TYPE_U8: {
        u8 *var = (u8 *)mLookup->GetVarPointer();
        int value = *var;
        if (button == 0)
            value -= step;
        else
            value += step;
        int clamped;
        if (value < 0)
            clamped = 0;
        else
            clamped = value > 255 ? 255 : value;
        *var = clamped;
        break;
    }
    case ECheatLookup::TYPE_S8: {
        s8 *var = (s8 *)mLookup->GetVarPointer();
        int value = *var;
        if (button == 0)
            value -= step;
        else
            value += step;
        int clamped;
        if (value < -128)
            clamped = -128;
        else
            clamped = value > 127 ? 127 : value;
        *var = clamped;
        break;
    }
    case ECheatLookup::TYPE_S16: {
        s16 *var = (s16 *)mLookup->GetVarPointer();
        int value = *var;
        if (button == 0)
            value -= step;
        else
            value += step;
        int clamped;
        if (value < -32768)
            clamped = -32768;
        else
            clamped = value > 32767 ? 32767 : value;
        *var = clamped;
        break;
    }
    }
}
#endif
