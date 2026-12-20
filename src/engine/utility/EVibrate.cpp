#include "engine/utility/EVibrate.h"

// Wii: EVibrate's methods (engine/utility). Only the constructor so far.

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
