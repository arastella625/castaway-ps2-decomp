#include "engine/utility/EVibrate.h"

// Wii: EVibrate's methods (engine/utility). The constructor and StopAllVibration so far.

EVibrate::EVibrate()
{
    field_0x0 = 0;
    field_0x4 = 0;
    memset(s_u8SysAlign, 0xFF, 6);
    s_u8SysAlign[0] = 0;
    s_u8SysAlign[1] = 1;
    mPads[0].field_0x30 = 0;
    mPads[1].field_0x30 = 0;
    mPads[0].field_0x36 = 0;
    mPads[1].field_0x36 = 0;
}

void EVibrate::StopAllVibration()
{
    if (field_0x0) {
        StopVibration(0);
        StopVibration(1);
    }
}

bool EVibrate::VibrateAll(u8 pad, f32 low, f32 high, f32 lowTime, f32 highTime)
{
    if (!field_0x0 || IsPadInvalidInline(pad) || !IsPadReady(pad))
        return false;
    g_vibrateTimer.Start(&mPads[pad], low, high, lowTime, highTime);
    return true;
}

bool EVibrate::IsPadInvalid(u8 pad)
{
    return pad >= 2;
}
