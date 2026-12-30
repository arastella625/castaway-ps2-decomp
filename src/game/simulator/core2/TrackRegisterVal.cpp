#include "game/simulator/core2/HitMan.h"

// Wii: s_activeDuckPri, the highest priority in cHitMan's duck map.
extern int s_activeDuckPri; // 0x4922F0

// 0x1DBAF0. Wii: RegisterVal, what SetRegister stored; 1 for a register there isn't.
int cTrack::RegisterVal(int reg)
{
    switch (reg) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        return mRegisters[reg - 1];
    case 9:
        return field_0x74;
    case 10:
        return mPan;
    case 11:
        return field_0x7c;
    case 12:
        return field_0x80;
    case 13:
        return field_0x84;
    case 14:
        return field_0x88;
    case 15:
        return field_0x8c;
    case 16:
        return field_0x90;
    case 17:
        return s_activeDuckPri;
    }
    return 1;
}
